// NationalMemorial: the National Martyrs' Memorial of Bangladesh (Jatiyo Smriti Soudho)
// at the end of its reflecting pool. The scene is drawn once into RAM, mirrored into
// the water, then a small flag waves and ripples move on the pool.
//
//   memorial.*      the scene and its animation
//   flag.*          waving-flag renderer (used for the small flag)
//   colors.h        RGB565 helpers (blend565, scale565) and the flag colours

#include <MTK_SDI_TFT.h>
#include "flag.h"
#include "memorial.h"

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

  initFlagShades();
}

void loop() {
  drawMemorial();         // never returns: the animation runs forever
}
