#pragma once

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include "driver/spi_master.h"

// 3-wire SPI (9-bit frames, no DC pin) display driver for ESP32, using hardware SPI (VSPI) + DMA.
// Built on Adafruit_GFX, so all GFX drawing functions (lines, circles, text...) work.
// Function names follow the Adafruit ST77xx / SPITFT libraries. Constants use a
// chip-neutral TFT_ prefix: the commands are standard MIPI DCS, shared by the
// ST7789, GC9306 and similar controllers.

// Commands (MIPI DCS)
#define TFT_SWRESET  0x01
#define TFT_SLPOUT   0x11
#define TFT_INVOFF   0x20
#define TFT_INVON    0x21
#define TFT_GAMSET   0x26
#define TFT_DISPON   0x29
#define TFT_CASET    0x2A
#define TFT_RASET    0x2B
#define TFT_RAMWR    0x2C
#define TFT_MADCTL   0x36
#define TFT_COLMOD   0x3A

// MADCTL bits
#define TFT_MADCTL_MY   0x80
#define TFT_MADCTL_MX   0x40
#define TFT_MADCTL_MV   0x20
#define TFT_MADCTL_ML   0x10
#define TFT_MADCTL_RGB  0x00
#define TFT_MADCTL_BGR  0x08

// Colours (RGB565)
#define TFT_BLACK    0x0000
#define TFT_WHITE    0xFFFF
#define TFT_RED      0xF800
#define TFT_GREEN    0x07E0
#define TFT_BLUE     0x001F
#define TFT_CYAN     0x07FF
#define TFT_MAGENTA  0xF81F
#define TFT_YELLOW   0xFFE0
#define TFT_ORANGE   0xFC00

class MTK_SDI_TFT : public Adafruit_GFX {
public:
  MTK_SDI_TFT(int8_t cs, int8_t sda, int8_t sck, int8_t rst = -1,   // sda = data, sck = clock
             spi_host_device_t host = SPI3_HOST);   // SPI3_HOST = VSPI

  // Returns false if the SPI bus, device or buffers could not be set up.
  // Safe to call again (re-runs the panel reset and init commands).
  bool init(uint16_t width = 240, uint16_t height = 320);
  void setSPISpeed(uint32_t freq);
  void setRotation(uint8_t newRotation) override;
  void invertDisplay(bool invert) override;

  // Panel-specific MADCTL bits (mirror MX/MY, axis swap MV, colour order BGR).
  // They are combined with every rotation, so setRotation() keeps them.
  void setPanelMADCTL(uint8_t bits);

  // Software gamma correction for panels whose mid-tones come out too bright or too
  // dark. Every colour channel is remapped as out = in ^ gamma before it is sent.
  // gamma > 1 darkens the mid-tones (deeper colours), < 1 brightens them, 1 = off.
  void setSoftwareGamma(float gamma);

  void drawPixel(int16_t x, int16_t y, uint16_t color) override;
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override;
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) override;
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) override;
  void fillScreen(uint16_t color) override;

  // Fast path for RAM bitmaps. Adafruit_GFX::drawRGBBitmap is not virtual, so this
  // is only used when called on an MTK_SDI_TFT object (not through an Adafruit_GFX &).
  using Adafruit_GFX::drawRGBBitmap;
  void drawRGBBitmap(int16_t x, int16_t y, uint16_t *pcolors, int16_t w, int16_t h);

  void setAddrWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
  void sendCommand(uint8_t commandByte, const uint8_t *dataBytes = nullptr, uint8_t numDataBytes = 0);

  // 8-bit R, G, B -> 16-bit RGB565 (same as Adafruit_SPITFT::color565)
  uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

private:
  int8_t   _cs, _sda, _sck, _rst;
  spi_host_device_t _host;
  uint16_t _panelWidth, _panelHeight;   // native size, before rotation
  uint32_t _freq;
  spi_device_handle_t _spi;
  uint8_t *_chunkBuf;      // packed pixels
  uint8_t *_cmdBuf;        // packed command/parameter frames
  int32_t  _packedColor;   // colour currently in _chunkBuf, -1 = none
  uint8_t  _panelMadctl;   // panel-specific MADCTL bits
  bool     _inverted;
  bool     _ready;         // init() succeeded
  bool     _gammaOn;       // software gamma tables in use
  uint8_t  _gamma5[32];    // red and blue (5 bits)
  uint8_t  _gamma6[64];    // green (6 bits)

  uint16_t applyGamma(uint16_t c) const {
    if (!_gammaOn) return c;
    return (_gamma5[c >> 11] << 11) | (_gamma6[(c >> 5) & 0x3F] << 5) | _gamma5[c & 0x1F];
  }

  bool spiBegin();
  bool addDevice();
  void sendFrames(const uint16_t *frames, uint8_t count);
  void sendPixels(uint32_t pixels);
  void packColor(uint16_t color);
  void csLow()  { digitalWrite(_cs, LOW); }
  void csHigh() { digitalWrite(_cs, HIGH); }
};

#include "MTK_SDI_FPS.h"   // FPSCounter comes with the display library
