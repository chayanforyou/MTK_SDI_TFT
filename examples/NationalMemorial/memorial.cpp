// National Memorial (Jatiyo Smriti Soudho)
// Clean front view: the memorial at the end of a long reflecting pool, under a blue sky.
// Drawn once into 4 RAM canvases (horizontal bands), the water gets a mirrored
// reflection, then it is sent to the screen; after that the small flag waves and
// ripples move on the water.

#include "memorial.h"
#include "flag.h"
#include "colors.h"
#include <MTK_SDI_TFT.h>

extern MTK_SDI_TFT tft;

#define SCR_W     240
#define SCR_H     320
#define BANDS     4
#define BAND_H    (SCR_H / BANDS)

#define GROUND_Y  190        // memorial base / far end of the pool
#define WATER_END 316        // near end of the pool

// Pool water: narrow at the memorial, wide at the bottom of the screen
#define POOL_TOP_L  110
#define POOL_TOP_R  130
#define POOL_BOT_L  34
#define POOL_BOT_R  206

// Small flag beside the memorial
#define SMALL_FLAG_X       37
#define SMALL_FLAG_Y       113
#define SMALL_FLAG_W       30
#define SMALL_FLAG_H       18
#define SMALL_FLAG_MARGIN  2          // room above/below the cloth for the wave
#define SMALL_FLAG_BOX_H   (SMALL_FLAG_H + 2 * SMALL_FLAG_MARGIN)

static const WaveParams SMALL_FLAG = {
  SMALL_FLAG_W, SMALL_FLAG_H,
  SMALL_FLAG_MARGIN,   // margin
  0.8f,                // amplitude (px)
  24.0f,               // wavelength (px)
  4.0f,                // speed (rad/s)
};

#define C_SKY_TOP    0x3BDA   // #3A7BD5
#define C_SKY_LOW    0xCF5E   // #CFE8F7
#define C_CLOUD      0xFFFF
#define C_MON_LIGHT  0xD69A   // memorial greys, light -> dark
#define C_MON_MID    0xB5B6
#define C_MON_DARK   0x9492
#define C_MON_EDGE   0xEF7D
#define C_BRICK      0xA285
#define C_LAWN_FAR   0x7E0B
#define C_LAWN_NEAR  0x3B84
#define C_WATER      0x3A2F
#define C_POOL_EDGE  0xC618
#define C_POLE       0xBDF7
#define C_BIRD       0x2945

static GFXcanvas16 *band[BANDS] = { nullptr };

// One pixel of the stored scene, whichever band it is in
static uint16_t &scenePx(int16_t x, int16_t y) {
  return band[y / BAND_H]->getBuffer()[(y % BAND_H) * SCR_W + x];
}

static int16_t waterLeft(int16_t y) {
  return POOL_TOP_L - (int32_t)(y - GROUND_Y) * (POOL_TOP_L - POOL_BOT_L) / (WATER_END - GROUND_Y);
}
static int16_t waterRight(int16_t y) {
  return POOL_TOP_R + (int32_t)(y - GROUND_Y) * (POOL_BOT_R - POOL_TOP_R) / (WATER_END - GROUND_Y);
}
static bool inWater(int16_t x, int16_t y) {
  return y > GROUND_Y + 2 && y < WATER_END && x > waterLeft(y) && x < waterRight(y);
}

static void fillQuad(Adafruit_GFX &canvas, int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                     int16_t x2, int16_t y2, int16_t x3, int16_t y3, uint16_t c) {
  canvas.fillTriangle(x0, y0, x1, y1, x2, y2, c);
  canvas.fillTriangle(x0, y0, x2, y2, x3, y3, c);
}

// ===================== Scene =====================
// Every drawing function takes the canvas and offsetY, the band's vertical offset
// (0, -80, -160, -240), so the same code draws into any of the 4 bands.

// 7 pairs of triangular walls, lower and wider outside, taller and narrower towards the
// centre; the innermost pair forms the 150 ft peak. Lit left faces, shaded right faces.
static void drawMonument(Adafruit_GFX &canvas, int16_t offsetY) {
  const int16_t cx = SCR_W / 2, groundY = GROUND_Y;
  const int16_t walls[][2] = {      // { height, half width at the ground }
    { 42, 100 }, { 60, 86 }, { 79, 72 }, { 99, 57 }, { 120, 42 }, { 141, 27 }, { 160, 12 },
  };
  const uint16_t shades[] = { C_MON_DARK, C_MON_MID, C_MON_LIGHT };

  for (uint8_t i = 0; i < 7; i++) {
    int16_t peak = groundY - walls[i][0], halfWidth = walls[i][1];
    canvas.fillTriangle(cx, peak + offsetY, cx - halfWidth, groundY + offsetY, cx, groundY + offsetY, shades[(i + 1) % 3]);
    canvas.fillTriangle(cx, peak + offsetY, cx + halfWidth, groundY + offsetY, cx, groundY + offsetY, shades[i % 3]);
    canvas.drawLine(cx, peak + offsetY, cx - halfWidth, groundY + offsetY, C_MON_EDGE);
    canvas.drawLine(cx, peak + offsetY, cx + halfWidth, groundY + offsetY, C_MON_EDGE);
  }
  canvas.drawFastVLine(cx, groundY - 168 + offsetY, 9, C_MON_DARK);   // needle
  canvas.fillTriangle(cx, groundY - 9 + offsetY, cx - 9, groundY + offsetY, cx + 9, groundY + offsetY, C_BRICK);   // entrance
}

static void drawSky(Adafruit_GFX &canvas, int16_t offsetY) {
  for (int16_t y = 0; y < GROUND_Y; y += 2)
    canvas.fillRect(0, y + offsetY, SCR_W, 2, blend565(C_SKY_TOP, C_SKY_LOW, y * 32 / GROUND_Y));
}

static void drawBirds(Adafruit_GFX &canvas, int16_t offsetY) {
  const int16_t birds[][2] = { { 150, 30 }, { 164, 38 }, { 176, 28 } };
  for (auto &b : birds) {
    canvas.drawLine(b[0] - 4, b[1] + 2 + offsetY, b[0], b[1] + offsetY, C_BIRD);
    canvas.drawLine(b[0], b[1] + offsetY, b[0] + 4, b[1] + 2 + offsetY, C_BIRD);
  }
}

// Lawn (lighter in the distance), brick platform and walkway, pool edge and water
static void drawGround(Adafruit_GFX &canvas, int16_t offsetY) {
  for (int16_t y = GROUND_Y; y < SCR_H; y += 4)
    canvas.fillRect(0, y + offsetY, SCR_W, 4,
               blend565(C_LAWN_FAR, C_LAWN_NEAR, (y - GROUND_Y) * 32 / (SCR_H - GROUND_Y)));

  const int16_t groundY = GROUND_Y + offsetY;
  canvas.fillRect(14, groundY - 2, SCR_W - 28, 4, C_BRICK);
  fillQuad(canvas, POOL_TOP_L - 12, groundY, POOL_TOP_R + 12, groundY,   // walkway
           POOL_BOT_R + 44, SCR_H + offsetY, POOL_BOT_L - 44, SCR_H + offsetY, C_BRICK);
  fillQuad(canvas, POOL_TOP_L - 3, groundY, POOL_TOP_R + 3, groundY,   // pool edge
           POOL_BOT_R + 8, WATER_END + 4 + offsetY, POOL_BOT_L - 8, WATER_END + 4 + offsetY, C_POOL_EDGE);
  fillQuad(canvas, POOL_TOP_L, groundY + 2, POOL_TOP_R, groundY + 2,   // water
           POOL_BOT_R, WATER_END + offsetY, POOL_BOT_L, WATER_END + offsetY, C_WATER);
}

// Pole of the small flag; the cloth itself is drawn only when it won't be animated
static void drawFlagPole(Adafruit_GFX &canvas, int16_t offsetY, bool withCloth) {
  canvas.drawFastVLine(SMALL_FLAG_X - 1, SMALL_FLAG_Y - 1 + offsetY, GROUND_Y - (SMALL_FLAG_Y - 1), C_POLE);
  if (withCloth) {
    canvas.fillRect(SMALL_FLAG_X, SMALL_FLAG_Y + offsetY, SMALL_FLAG_W, SMALL_FLAG_H, BD_GREEN);
    canvas.fillCircle(SMALL_FLAG_X + SMALL_FLAG_W * 9 / 20, SMALL_FLAG_Y + SMALL_FLAG_H / 2 + offsetY, SMALL_FLAG_W / 5, BD_RED);
  }
}

// ---------- Clouds (flat 2D style) ----------
// Each cloud is a group of round puffs with a flat base: one solid colour, crisp edges,
// no outline. Smaller, farther clouds are see-through (opacity 32 = solid white).

#define MAX_PUFFS 6

struct CloudDef {
  int16_t cx, cy, base;        // centre and flat bottom line
  uint8_t opacity;             // 0..32
  int8_t  puffs[MAX_PUFFS][3]; // { dx, dy, radius }, radius 0 = unused
};

static const CloudDef CLOUDS[] = {
  { 46, 44, 58,  29, { {-26, 6, 10}, {-12, -1, 14}, {6, -6, 17}, {24, 0, 13}, {38, 6, 9}, {0, 4, 12} } },
  { 192, 76, 88, 24, { {-22, 4, 9}, {-8, -3, 13}, {9, -2, 14}, {24, 4, 10}, {0, 0, 0}, {0, 0, 0} } },
  { 206, 22, 31, 18, { {-11, 2, 7}, {1, -2, 10}, {13, 3, 7}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0} } },
};

static bool inCloud(const CloudDef &cl, int16_t x, int16_t y) {
  if (y > cl.base) return false;
  for (auto &p : cl.puffs) {
    if (!p[2]) continue;
    int16_t dx = x - (cl.cx + p[0]), dy = y - (cl.cy + p[1]);
    if (dx * dx + dy * dy <= p[2] * p[2]) return true;
  }
  return false;
}

// Works on the canvases directly (needs the sky already drawn to blend with)
static void addClouds() {
  for (const CloudDef &cl : CLOUDS) {
    int16_t top = cl.base, left = SCR_W, right = 0;
    for (auto &p : cl.puffs) {
      if (!p[2]) continue;
      top   = min<int16_t>(top, cl.cy + p[1] - p[2]);
      left  = min<int16_t>(left, cl.cx + p[0] - p[2]);
      right = max<int16_t>(right, cl.cx + p[0] + p[2]);
    }
    top = max<int16_t>(top, 0); left = max<int16_t>(left, 0); right = min<int16_t>(right, SCR_W - 1);

    for (int16_t y = top; y <= cl.base; y++)
      for (int16_t x = left; x <= right; x++)
        if (inCloud(cl, x, y)) scenePx(x, y) = blend565(scenePx(x, y), C_CLOUD, cl.opacity);
  }
}

// Mirror the sky + memorial into the water
static void addReflection() {
  for (int16_t y = GROUND_Y + 3; y < WATER_END; y++) {
    int16_t srcY = 2 * GROUND_Y - y;
    for (int16_t x = waterLeft(y) + 1; x < waterRight(y); x++)
      scenePx(x, y) = blend565(C_WATER, scenePx(x, srcY), 14);
  }
}

// ===================== Animation =====================

// ---------- Ripples on the water ----------

#define RIPPLES   4
#define RIP_MAX   12          // largest ripple radius
#define RIP_W     (2 * RIP_MAX + 1)
#define RIP_H     (2 * (RIP_MAX / 3) + 1)
#define RIP_MS    40          // one ripple step

static int16_t rippleX[RIPPLES], rippleY[RIPPLES];
static int16_t rippleRadius[RIPPLES];
static int16_t rippleWait[RIPPLES];      // steps to wait before the ripple appears

// Ripple = flat ellipse ring (water seen at an angle), fading as it grows.
// ring = false just puts the original water back.
static void drawRipple(int16_t cx, int16_t cy, int16_t rad, bool ring) {
  int16_t x0 = cx - RIP_MAX, y0 = cy - RIP_MAX / 3;
  if (x0 < 0 || y0 < 0 || x0 + RIP_W > SCR_W || y0 + RIP_H > SCR_H) return;

  uint16_t box[RIP_W * RIP_H];
  for (int16_t r = 0; r < RIP_H; r++)
    for (int16_t c = 0; c < RIP_W; c++)
      box[r * RIP_W + c] = scenePx(x0 + c, y0 + r);

  if (ring && rad > 0) {
    uint8_t alpha = 18 - rad * 16 / RIP_MAX;
    for (int16_t r = 0; r < RIP_H; r++) {
      for (int16_t c = 0; c < RIP_W; c++) {
        float dx = (c - RIP_MAX) / (float)rad;
        float dy = (r - RIP_MAX / 3) / (rad / 3.0f + 0.5f);
        float d  = dx * dx + dy * dy;
        if (d > 0.7f && d < 1.3f && inWater(x0 + c, y0 + r))
          box[r * RIP_W + c] = blend565(box[r * RIP_W + c], TFT_WHITE, alpha);
      }
    }
  }
  tft.drawRGBBitmap(x0, y0, box, RIP_W, RIP_H);
}

static void newRipple(uint8_t i) {
  int16_t y = random(GROUND_Y + 40, WATER_END - RIP_MAX / 3 - 2);
  int16_t l = waterLeft(y) + RIP_MAX + 2, r = waterRight(y) - RIP_MAX - 2;
  rippleY[i]      = y;
  rippleX[i]      = (r > l) ? random(l, r) : (l + r) / 2;
  rippleRadius[i] = 0;
  rippleWait[i]   = random(0, 30);
}

static void stepRipples() {
  for (uint8_t i = 0; i < RIPPLES; i++) {
    if (rippleWait[i] > 0) { rippleWait[i]--; continue; }

    rippleRadius[i]++;
    if (rippleRadius[i] > RIP_MAX) { drawRipple(rippleX[i], rippleY[i], 0, false); newRipple(i); }
    else                           drawRipple(rippleX[i], rippleY[i], rippleRadius[i], true);
  }
}

// ---------- Small waving flag ----------
// The stored scene is copied in as the background, so the sky shows through as it moves.
static void drawSmallFlag(float t) {
  static uint16_t box[SMALL_FLAG_W * SMALL_FLAG_BOX_H];
  for (int16_t row = 0; row < SMALL_FLAG_BOX_H; row++)
    for (int16_t fx = 0; fx < SMALL_FLAG_W; fx++)
      box[row * SMALL_FLAG_W + fx] = scenePx(SMALL_FLAG_X + fx, SMALL_FLAG_Y - SMALL_FLAG_MARGIN + row);

  renderWavingFlag(box, SMALL_FLAG, t);
  tft.drawRGBBitmap(SMALL_FLAG_X, SMALL_FLAG_Y - SMALL_FLAG_MARGIN, box, SMALL_FLAG_W, SMALL_FLAG_BOX_H);
}

static void animate() {   // runs forever: the show ends on this scene
  for (uint8_t i = 0; i < RIPPLES; i++) newRipple(i);

  // FPS box background = the sky colour at the top, so it blends in
  FPSCounter fps(tft, TFT_YELLOW, blend565(C_SKY_TOP, C_SKY_LOW, 8 * 32 / GROUND_Y), FPS_TOP_LEFT);
  fps.begin();

  uint32_t start = millis(), lastRipple = 0;
  while (true) {
    uint32_t now = millis();
    drawSmallFlag((now - start) / 1000.0f);
    fps.frame();
    if (now - lastRipple >= RIP_MS) {
      lastRipple = now;
      stepRipples();
    }
  }
}

// ===================== Entry =====================

void drawMemorial() {
  bool ok = true;
  for (uint8_t i = 0; i < BANDS; i++) {
    band[i] = new GFXcanvas16(SCR_W, BAND_H);
    if (!band[i]->getBuffer()) ok = false;
  }

  if (!ok) {                     // not enough RAM: draw directly, no clouds/reflection/animation
    drawSky(tft, 0);
    drawBirds(tft, 0);
    drawMonument(tft, 0);
    drawGround(tft, 0);
    drawFlagPole(tft, 0, true);
    while (true) delay(1000);
  }

  for (uint8_t i = 0; i < BANDS; i++) drawSky(*band[i], -i * BAND_H);
  addClouds();
  for (uint8_t i = 0; i < BANDS; i++) {
    int16_t offsetY = -i * BAND_H;
    drawBirds(*band[i], offsetY);
    drawMonument(*band[i], offsetY);
    drawGround(*band[i], offsetY);
    drawFlagPole(*band[i], offsetY, false);
  }
  addReflection();

  for (uint8_t i = 0; i < BANDS; i++)
    tft.drawRGBBitmap(0, i * BAND_H, band[i]->getBuffer(), SCR_W, BAND_H);

  animate();
}
