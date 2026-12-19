// DisplayTest: fills the screen with 8 colours, then shows colour bars.
// Use it first with a new panel: it tells you whether the picture is mirrored,
// rotated, or has swapped / inverted colours.

#include <MTK_SDI_TFT.h>

// Panel pins -> ESP32 pins. SCK 18 and SDA 23 are VSPI's native pins (needed for 80 MHz).
#define TFT_CS    19
#define TFT_SDA   23
#define TFT_SCK   18
#define TFT_RST   21

MTK_SDI_TFT tft(TFT_CS, TFT_SDA, TFT_SCK, TFT_RST);

void setup() {
  tft.setSPISpeed(40000000);   // 40 MHz. Lower it if you see stripes or garbage.
  tft.init(240, 320);

  // ---------- Panel settings: keep ONE block active ----------

  // ST7789 (ID 85 85 52): the defaults work.
  tft.setRotation(2);
  tft.invertDisplay(false);

  // Unidentified chip (ID FF 89 01): rotate + invert + gamma.
  // tft.setPanelMADCTL(TFT_MADCTL_MV);
  // tft.setRotation(2);
  // tft.invertDisplay(true);
  // const uint8_t gamma = 0x04;
  // tft.sendCommand(TFT_GAMSET, &gamma, 1);
  // tft.setSoftwareGamma(1.6);          // 0.5 to 3.0; 1.0 = off, higher = deeper colours

  // GC9306 (ID 00 93 06): mirror + BGR.
  // tft.setPanelMADCTL(TFT_MADCTL_MX | TFT_MADCTL_BGR);
  // tft.setRotation(2);
  // tft.invertDisplay(false);
}

void loop() {
  // The first screen must be RED. Blue first = add TFT_MADCTL_BGR.
  // Cyan first = use invertDisplay(true).
  const uint16_t colors[] = {
    TFT_RED, TFT_GREEN, TFT_BLUE, TFT_WHITE,
    TFT_YELLOW, TFT_CYAN, TFT_MAGENTA, TFT_BLACK,
  };
  for (uint16_t c : colors) {
    tft.fillScreen(c);
    delay(500);
  }

  // Bars, left to right: white, yellow, cyan, green, magenta, red, blue, black
  const uint16_t bars[] = {
    TFT_WHITE, TFT_YELLOW, TFT_CYAN, TFT_GREEN,
    TFT_MAGENTA, TFT_RED, TFT_BLUE, TFT_BLACK,
  };
  int16_t w = tft.width() / 8;
  for (uint8_t i = 0; i < 8; i++) {
    tft.fillRect(i * w, 0, w, tft.height(), bars[i]);
  }
  delay(3000);
}
