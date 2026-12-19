#include "flag.h"
#include "colors.h"
#include <MTK_SDI_TFT.h>
#include "bijoy_dibos.h"    // "বিজয় দিবস" as an anti-aliased bitmap

extern MTK_SDI_TFT tft;

// ===================== Shared waving-flag renderer =====================

#define SHADES      32
#define MAX_FLAG_W  240

static uint16_t greenShade[SHADES], redShade[SHADES];   // brightness 0.7 (dark) .. 1.3 (light)

void initFlagShades() {
  for (uint8_t i = 0; i < SHADES; i++) {
    float f = 0.7f + 0.6f * i / (SHADES - 1);
    greenShade[i] = scale565(BD_GREEN, f);
    redShade[i]   = scale565(BD_RED, f);
  }
}

// Each column moves up/down on a sine wave. The wave is 0 at the pole, grows
// towards the free end and travels away from the pole.
// Smoothness: movement follows time (not frame count), columns move by fractions
// of a pixel (edges blended with the background), the circle edge is anti-aliased,
// and the light/dark shading changes gradually.
void renderWavingFlag(uint16_t *buf, const WaveParams &p, float t, float ramp) {
  const float waveNumber = 2 * PI / p.wavelength;   // radians per pixel
  const float cx     = p.w * 9 / 20.0f;        // circle centre at 9/20 of the length
  const float cy     = p.h / 2.0f;
  const float radius = p.w / 5.0f;             // radius = 1/5 of the length
  const int16_t rows = p.h + 2 * p.margin;

  float   dy[MAX_FLAG_W];
  uint8_t shade[MAX_FLAG_W];
  for (int16_t fx = 0; fx < p.w; fx++) {
    float reach = (float)(fx + 1) / p.w;
    float s     = waveNumber * fx - p.speed * t;
    dy[fx]      = p.amplitude * ramp * reach * sinf(s);
    float light = 1.0f + 0.3f * cosf(s) * reach * ramp;                     // 0.7 .. 1.3
    shade[fx]   = constrain(lroundf((light - 0.7f) / 0.6f * (SHADES - 1)), 0, SHADES - 1);
  }

  for (int16_t row = 0; row < rows; row++) {
    uint16_t *line = buf + row * p.w;
    for (int16_t fx = 0; fx < p.w; fx++) {
      float fy = row - p.margin - dy[fx];       // position inside the cloth, with fraction
      if (fy <= -1.0f || fy >= p.h) continue;   // outside the cloth: keep the background

      uint16_t bg    = line[fx];
      uint16_t green = greenShade[shade[fx]];
      uint16_t red   = redShade[shade[fx]];
      uint16_t c     = green;

      // Circle, with a soft 1-pixel edge
      float ddx = fx - cx, ddy = fy - cy;
      if (fabsf(ddx) <= radius + 1 && fabsf(ddy) <= radius + 1) {
        float inside = radius - sqrtf(ddx * ddx + ddy * ddy) + 0.5f;     // >1 red, <0 green
        if (inside >= 1.0f)     c = red;
        else if (inside > 0.0f) c = blend565(green, red, inside * 32);
      }

      // Top and bottom edges of the cloth, blended with the background
      if (fy < 0.0f)            c = blend565(bg, c, (1.0f + fy) * 32);
      else if (fy > p.h - 1.0f) c = blend565(bg, c, (p.h - fy) * 32);

      line[fx] = c;
    }
  }
}

// ===================== Flag screen =====================

// Flag ratio 10:6
#define FLAG_W      160
#define FLAG_H      96
#define FLAG_X      37          // just right of the pole
#define FLAG_TOP    30
#define WAVE_MS     8000        // how long the flag waves

#define WAVE_AMPLITUDE  8        // max wave height (px) at the free end
#define WAVE_H          (FLAG_H + 2 * WAVE_AMPLITUDE)

static const WaveParams BIG_FLAG = {
  FLAG_W, FLAG_H,
  WAVE_AMPLITUDE,      // margin (room for the wave above and below)
  WAVE_AMPLITUDE,      // amplitude (px)
  110.0f,              // wavelength (px)
  4.0f,                // speed (rad/s)
};

#define TEXT_MARGIN_RIGHT  18          // "বিজয় দিবস" gap from the right edge
#define TEXT_MARGIN_BOTTOM 20          // ...and from the bottom edge

#define POLE_X      31
#define POLE_W      6
#define POLE_TOP    16
#define POLE_COLOR  0xC618      // light grey
#define BASE_COLOR  0x7BEF      // dark grey
#define GOLD        0xFEA0

static bool inCircle(int16_t fx, int16_t fy) {
  int16_t dx = fx - FLAG_W * 9 / 20;
  int16_t dy = fy - FLAG_H / 2;
  int16_t r  = FLAG_W / 5;
  return dx * dx + dy * dy < r * r;
}

static void drawPole() {
  int16_t bottom = tft.height();

  tft.fillRect(POLE_X - 20, bottom - 14, POLE_W + 40, 14, BASE_COLOR);

  // Pole grows from the bottom of the screen to the top
  for (int16_t y = bottom - 14; y > POLE_TOP; y -= 8) {
    int16_t top = max<int16_t>(y - 8, POLE_TOP);
    tft.fillRect(POLE_X, top, POLE_W, y - top, POLE_COLOR);
    delay(15);
  }
  tft.fillCircle(POLE_X + POLE_W / 2, POLE_TOP - 4, 6, GOLD);
}

// Draw the flat flag from left (pole) to right, 8 columns at a time
static void revealFlag() {
  static uint16_t strip[8 * FLAG_H];

  for (int16_t x0 = 0; x0 < FLAG_W; x0 += 8) {
    for (int16_t fy = 0; fy < FLAG_H; fy++)
      for (int16_t i = 0; i < 8; i++)
        strip[fy * 8 + i] = inCircle(x0 + i, fy) ? BD_RED : BD_GREEN;
    tft.drawRGBBitmap(FLAG_X + x0, FLAG_TOP, strip, 8, FLAG_H);
    delay(25);
  }
}

// Bangla text can't use the built-in ASCII font, so it is stored as a ready-made
// bitmap (rendered on the computer with a Bangla font) and blended onto the background.
static void drawBijoyDibos(int16_t x, int16_t y, uint16_t color, uint16_t bg) {
  static uint16_t buf[BIJOY_W * BIJOY_H];
  for (uint32_t i = 0; i < BIJOY_W * BIJOY_H; i++) {
    uint8_t a = pgm_read_byte(&BIJOY_ALPHA[i]);
    buf[i] = blend565(bg, color, (a * 32 + 127) / 255);
  }
  tft.drawRGBBitmap(x, y, buf, BIJOY_W, BIJOY_H);
}

static void waveFlag() {
  uint16_t *buf = (uint16_t *)malloc(FLAG_W * WAVE_H * sizeof(uint16_t));
  if (!buf) return;

  FPSCounter fps(tft);                 // yellow on black, top-right
  fps.begin();
  uint32_t start = millis();
  while (millis() - start < WAVE_MS) {
    float t = (millis() - start) / 1000.0f;
    memset(buf, 0, FLAG_W * WAVE_H * sizeof(uint16_t));               // black background
    renderWavingFlag(buf, BIG_FLAG, t, min(1.0f, t));                  // ease in over 1 s
    tft.drawRGBBitmap(FLAG_X, FLAG_TOP - WAVE_AMPLITUDE, buf, FLAG_W, WAVE_H);
    fps.frame();
  }
  free(buf);
}

void drawBangladeshFlag() {
  tft.fillScreen(TFT_BLACK);

  drawPole();
  revealFlag();
  drawBijoyDibos(tft.width() - BIJOY_W - TEXT_MARGIN_RIGHT, tft.height() - BIJOY_H - TEXT_MARGIN_BOTTOM,
                 TFT_WHITE, TFT_BLACK);
  waveFlag();
}
