#include "MTK_SDI_TFT.h"
#include "esp_heap_caps.h"

// Every byte goes out as 9 bits: 1 DC bit (0 = command, 1 = data) + 8 data bits.
// One pixel = 2 frames = 18 bits. 4 pixels = 72 bits = exactly 9 bytes, so the
// chunk buffer is one repeating pattern and any pixel count N is just its first N x 18 bits.

static const uint32_t CHUNK_PIXELS    = 3840;               // multiple of 4
static const uint32_t CHUNK_BYTES     = CHUNK_PIXELS / 4 * 9;
static const uint32_t DEFAULT_FREQ    = 40000000;           // 40 MHz
static const uint8_t  CMD_MAX_FRAMES  = 16;                 // frames per command transaction
static const uint32_t CMD_BUF_BYTES   = 32;                 // >= CMD_MAX_FRAMES * 9 / 8, multiple of 4
static const uint32_t POLL_MAX_PIXELS = 1024;               // small transfers skip the interrupt path

#define SDI_CMD(x)   ((uint16_t)(x))             // 9-bit frame with DC = 0
#define SDI_DATA(x)  ((uint16_t)(0x100 | (x)))   // 9-bit frame with DC = 1

MTK_SDI_TFT::MTK_SDI_TFT(int8_t cs, int8_t sda, int8_t sck, int8_t rst, spi_host_device_t host)
  : Adafruit_GFX(240, 320),
    _cs(cs), _sda(sda), _sck(sck), _rst(rst), _host(host),
    _panelWidth(240), _panelHeight(320),
    _freq(DEFAULT_FREQ), _spi(nullptr), _chunkBuf(nullptr), _cmdBuf(nullptr),
    _packedColor(-1), _panelMadctl(0), _inverted(false), _ready(false), _gammaOn(false) {}

bool MTK_SDI_TFT::init(uint16_t width, uint16_t height) {
  _panelWidth  = WIDTH  = width;
  _panelHeight = HEIGHT = height;

  if (!_spi) {                   // first call: set up the bus (a second init() reuses it)
    pinMode(_cs, OUTPUT);
    csHigh();
    if (!spiBegin()) return false;
  }
  _ready = true;

  if (_rst >= 0) {
    pinMode(_rst, OUTPUT);
    digitalWrite(_rst, LOW);
    delay(50);
    digitalWrite(_rst, HIGH);
    delay(150);
  }

  const uint8_t colmod = 0x55;   // 16-bit RGB565

  sendCommand(TFT_SWRESET); delay(150);
  sendCommand(TFT_SLPOUT);  delay(150);
  sendCommand(TFT_COLMOD, &colmod, 1);

  // Apply whatever rotation / inversion was chosen (also before init)
  setRotation(rotation);
  invertDisplay(_inverted);

  // Clear before turning the display on, so power-on garbage is never shown
  fillScreen(TFT_BLACK);
  sendCommand(TFT_DISPON);
  return true;
}

void MTK_SDI_TFT::setSPISpeed(uint32_t freq) {
  _freq = freq;
  if (_spi) {                    // already running: re-add the device at the new speed
    spi_bus_remove_device(_spi);
    _spi = nullptr;
    if (!addDevice()) _ready = false;
  }
}

void MTK_SDI_TFT::setPanelMADCTL(uint8_t bits) {
  _panelMadctl = bits;
  setRotation(rotation);         // re-send MADCTL with the new bits
}

void MTK_SDI_TFT::setSoftwareGamma(float gamma) {
  _gammaOn = (gamma > 0.0f && gamma != 1.0f);
  for (uint8_t i = 0; i < 32; i++) _gamma5[i] = lroundf(powf(i / 31.0f, gamma) * 31.0f);
  for (uint8_t i = 0; i < 64; i++) _gamma6[i] = lroundf(powf(i / 63.0f, gamma) * 63.0f);
  _packedColor = -1;             // the cached fill colour was packed with the old tables
}

void MTK_SDI_TFT::setRotation(uint8_t newRotation) {
  uint8_t madctl = 0;

  rotation = newRotation & 3;
  switch (rotation) {
    case 0:
      madctl  = TFT_MADCTL_MX | TFT_MADCTL_MY | TFT_MADCTL_RGB;
      _width  = _panelWidth;
      _height = _panelHeight;
      break;
    case 1:
      madctl  = TFT_MADCTL_MY | TFT_MADCTL_MV | TFT_MADCTL_RGB;
      _width  = _panelHeight;
      _height = _panelWidth;
      break;
    case 2:
      madctl  = TFT_MADCTL_RGB;
      _width  = _panelWidth;
      _height = _panelHeight;
      break;
    case 3:
      madctl  = TFT_MADCTL_MX | TFT_MADCTL_MV | TFT_MADCTL_RGB;
      _width  = _panelHeight;
      _height = _panelWidth;
      break;
  }

  // Panel bits flip the rotation's mirror/swap bits and set the colour order
  madctl ^= _panelMadctl;
  sendCommand(TFT_MADCTL, &madctl, 1);
}

void MTK_SDI_TFT::invertDisplay(bool invert) {
  _inverted = invert;
  sendCommand(invert ? TFT_INVON : TFT_INVOFF);
}

void MTK_SDI_TFT::sendCommand(uint8_t commandByte, const uint8_t *dataBytes, uint8_t numDataBytes) {
  if (!_ready) return;

  uint16_t frames[CMD_MAX_FRAMES];
  uint8_t  n = 0;
  frames[n++] = SDI_CMD(commandByte);

  csLow();
  for (uint8_t i = 0; i < numDataBytes; i++) {
    if (n == CMD_MAX_FRAMES) { sendFrames(frames, n); n = 0; }
    frames[n++] = SDI_DATA(dataBytes[i]);
  }
  sendFrames(frames, n);
  csHigh();
}

// CASET + RASET as 10 frames
static uint8_t windowFrames(uint16_t *f, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  uint16_t x1 = x + w - 1;
  uint16_t y1 = y + h - 1;
  uint8_t n = 0;
  f[n++] = SDI_CMD(TFT_CASET);
  f[n++] = SDI_DATA(x >> 8);  f[n++] = SDI_DATA(x & 0xFF);
  f[n++] = SDI_DATA(x1 >> 8); f[n++] = SDI_DATA(x1 & 0xFF);
  f[n++] = SDI_CMD(TFT_RASET);
  f[n++] = SDI_DATA(y >> 8);  f[n++] = SDI_DATA(y & 0xFF);
  f[n++] = SDI_DATA(y1 >> 8); f[n++] = SDI_DATA(y1 & 0xFF);
  return n;
}

void MTK_SDI_TFT::setAddrWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  if (!_ready) return;

  uint16_t frames[CMD_MAX_FRAMES];
  uint8_t  n = windowFrames(frames, x, y, w, h);
  csLow();
  sendFrames(frames, n);
  csHigh();
}

// ---------- Drawing (everything in Adafruit_GFX ends up here) ----------

// Window + RAMWR + colour = 13 frames, sent as one SPI transaction
void MTK_SDI_TFT::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (!_ready || x < 0 || y < 0 || x >= _width || y >= _height) return;

  uint16_t frames[CMD_MAX_FRAMES];
  uint8_t  n = windowFrames(frames, x, y, 1, 1);
  color = applyGamma(color);
  frames[n++] = SDI_CMD(TFT_RAMWR);
  frames[n++] = SDI_DATA(color >> 8);
  frames[n++] = SDI_DATA(color & 0xFF);

  csLow();
  sendFrames(frames, n);
  csHigh();
}

void MTK_SDI_TFT::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  if (!_ready) return;

  // Clip to the screen
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > _width)  w = _width  - x;
  if (y + h > _height) h = _height - y;
  if (w <= 0 || h <= 0) return;

  packColor(color);

  uint16_t frames[CMD_MAX_FRAMES];
  uint8_t  n = windowFrames(frames, x, y, w, h);
  frames[n++] = SDI_CMD(TFT_RAMWR);

  uint32_t total = (uint32_t)w * h;

  csLow();
  sendFrames(frames, n);
  for (uint32_t sent = 0; sent < total; sent += CHUNK_PIXELS) {
    sendPixels(min(CHUNK_PIXELS, total - sent));
  }
  csHigh();
}

void MTK_SDI_TFT::drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
  fillRect(x, y, w, 1, color);
}

void MTK_SDI_TFT::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
  fillRect(x, y, 1, h, color);
}

void MTK_SDI_TFT::fillScreen(uint16_t color) {
  fillRect(0, 0, _width, _height, color);
}

// Stream a block of different-coloured pixels in one go (much faster than drawPixel)
void MTK_SDI_TFT::drawRGBBitmap(int16_t x, int16_t y, uint16_t *pcolors, int16_t w, int16_t h) {
  if (!_ready || w <= 0 || h <= 0) return;
  if (x < 0 || y < 0 || x + w > _width || y + h > _height) {
    Adafruit_GFX::drawRGBBitmap(x, y, pcolors, w, h);   // partly off-screen: slow but clipped
    return;
  }

  _packedColor = -1;   // the chunk buffer is about to hold mixed pixels

  uint16_t frames[CMD_MAX_FRAMES];
  uint8_t  n = windowFrames(frames, x, y, w, h);
  frames[n++] = SDI_CMD(TFT_RAMWR);

  uint32_t total = (uint32_t)w * h;

  csLow();
  sendFrames(frames, n);
  for (uint32_t sent = 0; sent < total; sent += CHUNK_PIXELS) {
    uint32_t pixels = min(CHUNK_PIXELS, total - sent);

    // Pack each pixel as two 9-bit data frames, back to back
    uint8_t *p = _chunkBuf;
    uint32_t acc = 0;
    uint8_t  bits = 0;
    for (uint32_t i = 0; i < pixels; i++) {
      uint16_t c = applyGamma(pcolors[sent + i]);
      acc = (acc << 9) | 0x100 | (c >> 8);   bits += 9;
      while (bits >= 8) { bits -= 8; *p++ = acc >> bits; }
      acc = (acc << 9) | 0x100 | (c & 0xFF); bits += 9;
      while (bits >= 8) { bits -= 8; *p++ = acc >> bits; }
    }
    if (bits) *p = acc << (8 - bits);

    sendPixels(pixels);
  }
  csHigh();
}

// ---------- SPI internals ----------

bool MTK_SDI_TFT::spiBegin() {
  spi_bus_config_t bus = {};
  bus.mosi_io_num     = _sda;    // the panel's single data line (SDA)
  bus.miso_io_num     = -1;
  bus.sclk_io_num     = _sck;
  bus.quadwp_io_num   = -1;
  bus.quadhd_io_num   = -1;
  bus.max_transfer_sz = CHUNK_BYTES;

  esp_err_t err = spi_bus_initialize(_host, &bus, SPI_DMA_CH_AUTO);
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return false;   // INVALID_STATE: bus already set up

  if (!addDevice()) return false;

  _chunkBuf = (uint8_t *)heap_caps_malloc(CHUNK_BYTES, MALLOC_CAP_DMA);
  _cmdBuf   = (uint8_t *)heap_caps_malloc(CMD_BUF_BYTES, MALLOC_CAP_DMA);
  if (!_chunkBuf || !_cmdBuf) {
    heap_caps_free(_chunkBuf); _chunkBuf = nullptr;
    heap_caps_free(_cmdBuf);   _cmdBuf   = nullptr;
    spi_bus_remove_device(_spi);
    _spi = nullptr;
    return false;
  }
  return true;
}

bool MTK_SDI_TFT::addDevice() {
  spi_device_interface_config_t dev = {};
  dev.clock_speed_hz = _freq;
  dev.mode           = 0;
  dev.spics_io_num   = -1;   // CS is driven by hand so it stays LOW for the whole pixel stream
  dev.queue_size     = 1;
  if (spi_bus_add_device(_host, &dev, &_spi) != ESP_OK) {
    _spi = nullptr;
    return false;
  }
  return true;
}

// Pack up to CMD_MAX_FRAMES 9-bit frames back to back and send them in one transaction.
// A command frame (DC = 0) ends the previous command's parameters, so CASET, RASET,
// RAMWR and the first data can share one CS-low burst.
void MTK_SDI_TFT::sendFrames(const uint16_t *frames, uint8_t count) {
  if (!count) return;

  uint8_t *p = _cmdBuf;
  uint32_t acc = 0;
  uint8_t  bits = 0;
  for (uint8_t i = 0; i < count; i++) {
    acc = (acc << 9) | (frames[i] & 0x1FF); bits += 9;
    while (bits >= 8) { bits -= 8; *p++ = acc >> bits; }
  }
  if (bits) *p = acc << (8 - bits);

  spi_transaction_t t = {};
  t.length    = (uint32_t)count * 9;
  t.tx_buffer = _cmdBuf;
  spi_device_polling_transmit(_spi, &t);
}

// Send the first `pixels` pixels of the chunk buffer
void MTK_SDI_TFT::sendPixels(uint32_t pixels) {
  spi_transaction_t t = {};
  t.length    = pixels * 18;
  t.tx_buffer = _chunkBuf;
  if (pixels <= POLL_MAX_PIXELS) spi_device_polling_transmit(_spi, &t);   // less overhead
  else                           spi_device_transmit(_spi, &t);
}

// Fill the chunk buffer with one colour, as packed 9-bit frames
void MTK_SDI_TFT::packColor(uint16_t color) {
  if (_packedColor == color) return;

  uint16_t out = applyGamma(color);
  uint16_t frames[2] = { SDI_DATA(out >> 8), SDI_DATA(out & 0xFF) };

  uint8_t pattern[9] = {};
  uint8_t bit = 0;
  for (uint8_t f = 0; f < 8; f++) {
    for (int b = 8; b >= 0; b--, bit++) {
      if ((frames[f & 1] >> b) & 1) pattern[bit / 8] |= 0x80 >> (bit % 8);
    }
  }

  for (uint32_t i = 0; i < CHUNK_BYTES; i += 9) memcpy(_chunkBuf + i, pattern, 9);
  _packedColor = color;
}
