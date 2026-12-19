#include "eyes.h"
#include <MTK_SDI_TFT.h>

extern MTK_SDI_TFT tft;

// ---------- Settings ----------

#define EYE_COLOR   TFT_CYAN
#define EYE_BG      TFT_BLACK

// The display is used in portrait: 240 wide, 320 high.
// The eyes are drawn into an off-screen canvas first, then the finished picture is
// sent to the display, so a frame never shows half-drawn (no flicker).
// The canvas has 1 bit per pixel (eye or background): 240 x 160 needs only 4.8 KB.
// It is turned into colours a few rows at a time while it is sent.
#define VIEW_W      240
#define VIEW_H      160
#define VIEW_Y      80          // top of the canvas on the screen: (320 - 160) / 2
#define BAND_ROWS   20          // rows converted and sent in one go

#define EYE_GAP     100         // distance between the two eye centres
#define LOOK_X      24          // how far the eyes move sideways when looking left / right
#define LOOK_Y      18          // ...and up / down
#define SIDE_GROW   0.15f       // the eye on the side it looks at grows by this much, the other shrinks

#define FRAME_MS    33          // about 30 frames per second
#define MOOD_MS     5000        // time in each mood
#define BLINK_MS    180         // one blink: close and open again
#define EASE        0.22f       // 0..1, how fast a value moves to its target each frame (higher = snappier)

// ---------- Moods ----------

// Shape of one eye
struct EyeShape {
  float w, h;        // size in pixels
  float radius;      // corner radius
  float lid;         // 0..1: part of the eye covered by a flat upper lid (sleepy)
  float slant;       // > 0: lid slants down to the nose (angry), < 0: down to the outside (sad)
  float cheek;       // 0..1: a round cheek pushes up from below (happy)
};

struct Mood {
  EyeShape shape;
  float    lookRange;         // 0..1: how far it looks around
  float    lookDown;          // -1..1: where it looks on average (positive = down)
  float    bounce;            // pixels of up-and-down bobbing
  uint16_t blinkMin, blinkMax;   // time between blinks, ms
};

//                               w   h   radius lid   slant  cheek   look  down  bounce  blink
static const Mood NEUTRAL   = { { 66, 72, 19,  0.0f,  0.0f,  0.0f  }, 1.0f,  0.0f, 0,  1800, 4500 };
static const Mood HAPPY     = { { 70, 66, 20,  0.0f,  0.0f,  0.55f }, 0.4f, -0.2f, 4,  2500, 5000 };
static const Mood ANGRY     = { { 68, 60, 14,  0.0f,  0.55f, 0.0f  }, 0.5f,  0.2f, 0,  3000, 6000 };
static const Mood SAD       = { { 63, 60, 19,  0.0f, -0.5f,  0.0f  }, 0.3f,  0.7f, 0,  1500, 3500 };
static const Mood SURPRISED = { { 60, 88, 26,  0.0f,  0.0f,  0.0f  }, 0.3f, -0.2f, 0,  4000, 7000 };
static const Mood SLEEPY    = { { 72, 68, 19,  0.6f,  0.0f,  0.0f  }, 0.2f,  0.6f, 2,  1200, 2500 };

// The order the moods play in
static const Mood *const MOOD_ORDER[] = { &NEUTRAL, &HAPPY, &NEUTRAL, &ANGRY, &SAD, &SURPRISED, &SLEEPY };
#define MOOD_COUNT (sizeof(MOOD_ORDER) / sizeof(MOOD_ORDER[0]))

// ---------- State ----------

static GFXcanvas1 *canvas = nullptr;      // 1 = eye, 0 = background

static uint8_t  moodIndex = 0;
static uint32_t moodStart = 0;

static EyeShape shape = NEUTRAL.shape;     // current shape, eases to the mood's shape
static float    lookX = 0, lookY = 0;      // current look direction, -1..1
static float    lookTargetX = 0, lookTargetY = 0;
static uint32_t nextLook  = 0;
static uint32_t blinkStart = 0, nextBlink = 2000;

// Moves a value part of the way to its target
static inline void ease(float &value, float target) {
  value += (target - value) * EASE;
}

// ---------- Drawing ----------

// side: -1 = left eye, +1 = right eye. open: 1 = fully open, 0 = closed (blink).
static void drawEye(int8_t side, float open, float bobY) {
  float grow = 1.0f + SIDE_GROW * lookX * side;
  float w = shape.w * grow;
  float h = shape.h * grow * max(open, 0.08f);          // never thinner than a line

  float cx = VIEW_W / 2 + side * EYE_GAP / 2 + lookX * LOOK_X;
  float cy = VIEW_H / 2 + lookY * LOOK_Y + bobY;
  int16_t x0 = lroundf(cx - w / 2), y0 = lroundf(cy - h / 2);
  int16_t iw = lroundf(w),          ih = lroundf(h);
  int16_t x1 = x0 + iw - 1,         y1 = y0 + ih - 1;

  int16_t radius = min((int16_t)shape.radius, (int16_t)(min(iw, ih) / 2));
  canvas->fillRoundRect(x0, y0, iw, ih, radius, 1);

  // Everything below cuts parts of the eye away by drawing over it with 0 (background)

  if (shape.lid > 0.01f) {                                // flat upper lid
    canvas->fillRect(x0 - 1, y0 - 1, iw + 2, lroundf(ih * shape.lid) + 1, 0);
  }

  if (fabsf(shape.slant) > 0.02f) {                       // slanted upper lid
    int16_t drop   = lroundf(fabsf(shape.slant) * ih);
    int16_t inner  = (side < 0) ? x1 + 1 : x0 - 1;        // edge next to the nose
    int16_t outer  = (side < 0) ? x0 - 1 : x1 + 1;
    int16_t lowEnd = (shape.slant > 0) ? inner : outer;   // angry: low at the nose, sad: low outside
    canvas->fillTriangle(outer, y0 - 1, inner, y0 - 1, lowEnd, y0 + drop, 0);
  }

  if (shape.cheek > 0.02f) {                              // round cheek from below
    int16_t cheekR = iw;
    canvas->fillCircle(lroundf(cx), y1 + cheekR - lroundf(shape.cheek * ih), cheekR, 0);
  }
}

// Sends the 1-bit canvas to the display in colour, BAND_ROWS rows at a time.
// In the canvas each row is VIEW_W / 8 bytes, and the leftmost pixel is the top bit.
static void sendCanvas() {
  static uint16_t band[VIEW_W * BAND_ROWS];
  const uint8_t *bits       = canvas->getBuffer();
  const int16_t  rowBytes   = (VIEW_W + 7) / 8;

  for (int16_t top = 0; top < VIEW_H; top += BAND_ROWS) {
    int16_t rows = min(BAND_ROWS, VIEW_H - top);
    for (int16_t r = 0; r < rows; r++) {
      const uint8_t *row = bits + (top + r) * rowBytes;
      uint16_t      *out = band + r * VIEW_W;
      for (int16_t x = 0; x < VIEW_W; x++) {
        out[x] = (row[x >> 3] & (0x80 >> (x & 7))) ? EYE_COLOR : EYE_BG;
      }
    }
    tft.drawRGBBitmap(0, VIEW_Y + top, band, VIEW_W, rows);
  }
}

// ---------- Public ----------

bool beginEyes() {
  canvas = new GFXcanvas1(VIEW_W, VIEW_H);
  if (!canvas || !canvas->getBuffer()) return false;
  randomSeed(esp_random());
  tft.fillScreen(EYE_BG);
  moodStart = millis();
  return true;
}

void updateEyes() {
  static uint32_t lastFrame = 0;
  if (!canvas) return;
  while (millis() - lastFrame < FRAME_MS) delay(1);       // hold a steady frame rate
  uint32_t now = lastFrame = millis();

  // Next mood
  if (now - moodStart >= MOOD_MS) {
    moodStart = now;
    moodIndex = (moodIndex + 1) % MOOD_COUNT;
  }
  const Mood &mood = *MOOD_ORDER[moodIndex];

  // Shape eases to the mood's shape, so one expression flows into the next
  ease(shape.w,      mood.shape.w);
  ease(shape.h,      mood.shape.h);
  ease(shape.radius, mood.shape.radius);
  ease(shape.lid,    mood.shape.lid);
  ease(shape.slant,  mood.shape.slant);
  ease(shape.cheek,  mood.shape.cheek);

  // Now and then pick a new place to look at
  if (now >= nextLook) {
    lookTargetX = random(-100, 101) / 100.0f * mood.lookRange;
    lookTargetY = constrain(random(-100, 101) / 100.0f * mood.lookRange * 0.6f + mood.lookDown, -1.0f, 1.0f);
    nextLook    = now + random(500, 2200);
  }
  ease(lookX, lookTargetX);
  ease(lookY, lookTargetY);

  // Blink: the eye height goes 1 -> 0 -> 1 over BLINK_MS
  if (now >= nextBlink) {
    blinkStart = now;
    nextBlink  = now + random(mood.blinkMin, mood.blinkMax);
  }
  float open = 1.0f;
  if (now - blinkStart < BLINK_MS) {
    open = fabsf(1.0f - 2.0f * (now - blinkStart) / BLINK_MS);
  }

  float bobY = mood.bounce * sinf(now * 0.012f);

  canvas->fillScreen(0);
  drawEye(-1, open, bobY);
  drawEye(+1, open, bobY);
  sendCanvas();
}
