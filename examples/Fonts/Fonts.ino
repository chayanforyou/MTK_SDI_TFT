// Fonts: text on the display with different fonts, one page after another.
//
//   1. the built-in 6x8 font at sizes 1 to 4
//   2. sans-serif, 3. serif, 4. monospace (Adafruit GFX "Free" fonts)
//   5. tiny pixel fonts and a 7-segment style clock font
//   6. Bangla text in six styles, stored as bitmaps (bangla_styles.h)
//
// To use a custom font: #include <Fonts/NAME.h>, then tft.setFont(&NAME).
// tft.setFont() without a name goes back to the built-in font.
// With a custom font the cursor y is the text BASELINE, not the top of the text.
// All font files are in Adafruit_GFX_Library/src/Fonts. Each one uses some flash,
// so include only the fonts you need.

#include <MTK_SDI_TFT.h>

#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansOblique12pt7b.h>
#include <Fonts/FreeSans18pt7b.h>
#include <Fonts/FreeSerif9pt7b.h>
#include <Fonts/FreeSerifBold12pt7b.h>
#include <Fonts/FreeSerifItalic12pt7b.h>
#include <Fonts/FreeSerif18pt7b.h>
#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeMonoOblique12pt7b.h>
#include <Fonts/Picopixel.h>
#include <Fonts/TomThumb.h>
#include <Fonts/Org_01.h>
#include <Fonts/DigitalWF24pt7b.h>

#include "bangla_styles.h"   // "বাংলাদেশ" in six Bangla fonts, as anti-aliased bitmaps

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

#define PAGE_MS   4000     // how long each page stays
#define MARGIN_X  8
#define LINE_GAP  10       // space between two samples

int16_t lineY;             // top of the next sample

// Clears the screen and writes the page title in the built-in font
void startPage(const char *title) {
  tft.fillScreen(TFT_BLACK);
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(TFT_YELLOW);
  tft.setCursor(MARGIN_X, 6);
  tft.print(title);
  tft.drawFastHLine(0, 18, tft.width(), TFT_YELLOW);
  lineY = 28;
}

// One sample: the font's name in small grey text, then the text in that font
void showFont(const GFXfont *font, const char *name, const char *text, uint16_t color = TFT_WHITE) {
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextColor(0x8410);                      // grey
  tft.setCursor(MARGIN_X, lineY);
  tft.print(name);
  lineY += 12;

  // getTextBounds tells how far the text reaches above and below the baseline
  tft.setFont(font);
  int16_t x1, y1;
  uint16_t w, h;
  tft.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

  tft.setTextColor(color);
  tft.setCursor(MARGIN_X, lineY - y1);           // y1 is negative: moves the baseline down
  tft.print(text);
  lineY += h + LINE_GAP;
}

void pageBuiltIn() {
  startPage("Built-in font, sizes 1 to 4");
  tft.setTextColor(TFT_WHITE);
  for (uint8_t size = 1; size <= 4; size++) {
    tft.setTextSize(size);
    tft.setCursor(MARGIN_X, lineY);
    tft.print("Size ");
    tft.print(size);
    lineY += 8 * size + LINE_GAP;
  }

  // setTextColor(color, background) fills the box behind each letter, so new text
  // overwrites the old text without clearing the screen first (no flicker).
  tft.setTextSize(1);
  tft.setTextColor(0x8410);                      // grey
  tft.setCursor(MARGIN_X, lineY);
  tft.print("Text with a background colour:");
  lineY += 14;

  const char    *samples[]     = { " White on blue  ", " Black on yellow", " Yellow on red  " };
  const uint16_t colors[]      = { TFT_WHITE, TFT_BLACK,  TFT_YELLOW };
  const uint16_t backgrounds[] = { TFT_BLUE,  TFT_YELLOW, TFT_RED };
  tft.setTextSize(2);
  for (uint8_t i = 0; i < 3; i++) {
    tft.fillRect(MARGIN_X, lineY, 16 * 12 + 8, 24, backgrounds[i]);   // a box a bit bigger than the text
    tft.setTextColor(colors[i], backgrounds[i]);
    tft.setCursor(MARGIN_X + 4, lineY + 4);
    tft.print(samples[i]);
    lineY += 24 + 6;
  }
}

void pageSans() {
  startPage("Sans-serif");
  showFont(&FreeSans9pt7b,          "FreeSans9pt7b",          "Hello 123");
  showFont(&FreeSansBold12pt7b,     "FreeSansBold12pt7b",     "Hello 123", TFT_CYAN);
  showFont(&FreeSansOblique12pt7b,  "FreeSansOblique12pt7b",  "Hello 123", TFT_GREEN);
  showFont(&FreeSans18pt7b,         "FreeSans18pt7b",         "Hello 123", TFT_ORANGE);
}

void pageSerif() {
  startPage("Serif");
  showFont(&FreeSerif9pt7b,         "FreeSerif9pt7b",         "Hello 123");
  showFont(&FreeSerifBold12pt7b,    "FreeSerifBold12pt7b",    "Hello 123", TFT_CYAN);
  showFont(&FreeSerifItalic12pt7b,  "FreeSerifItalic12pt7b",  "Hello 123", TFT_GREEN);
  showFont(&FreeSerif18pt7b,        "FreeSerif18pt7b",        "Hello 123", TFT_ORANGE);
}

void pageMono() {
  startPage("Monospace");
  showFont(&FreeMono9pt7b,          "FreeMono9pt7b",          "Hello 123");
  showFont(&FreeMonoBold12pt7b,     "FreeMonoBold12pt7b",     "Hello 123", TFT_CYAN);
  showFont(&FreeMonoOblique12pt7b,  "FreeMonoOblique12pt7b",  "Hello 123", TFT_GREEN);
}

void pageSmallAndClock() {
  startPage("Tiny fonts and a clock font");
  showFont(&Picopixel,        "Picopixel",        "The quick brown fox 0123456789");
  showFont(&TomThumb,         "TomThumb",         "The quick brown fox 0123456789");
  showFont(&Org_01,           "Org_01",           "THE QUICK BROWN FOX 0123", TFT_CYAN);
  showFont(&DigitalWF24pt7b,  "DigitalWF24pt7b",  "12:45", TFT_GREEN);
}

// Bangla letters join and stack, which the GFX fonts cannot do. So the text was
// rendered on a computer with Bangla fonts and saved as bitmaps: one byte per
// pixel, 0 = background, 255 = text. Each one is blended onto the background colour.
void drawAlphaBitmap(const uint8_t *alpha, int16_t w, int16_t h,
                     int16_t x, int16_t y, uint16_t color, uint16_t bg) {
  static uint16_t buf[BANGLA_MAX_PIXELS];
  uint8_t r0 = bg >> 11,    g0 = (bg >> 5) & 0x3F,    b0 = bg & 0x1F;
  uint8_t r1 = color >> 11, g1 = (color >> 5) & 0x3F, b1 = color & 0x1F;
  for (int32_t i = 0; i < w * h; i++) {
    uint16_t a = pgm_read_byte(&alpha[i]);                    // 0..255
    uint8_t r = (r0 * (255 - a) + r1 * a + 127) / 255;
    uint8_t g = (g0 * (255 - a) + g1 * a + 127) / 255;
    uint8_t b = (b0 * (255 - a) + b1 * a + 127) / 255;
    buf[i] = (r << 11) | (g << 5) | b;
  }
  tft.drawRGBBitmap(x, y, buf, w, h);
}

void pageBangla() {
  startPage("Bangla text (bitmaps), 6 styles");

  // Text colour and background for each style. The last two sit on a colour strip.
  const uint16_t colors[]      = { TFT_WHITE, TFT_YELLOW, TFT_CYAN, TFT_ORANGE, TFT_WHITE, TFT_WHITE };
  const uint16_t backgrounds[] = { TFT_BLACK, TFT_BLACK,  TFT_BLACK, TFT_BLACK, 0x0349,    0xF148 };   // 0x0349 = flag green, 0xF148 = flag red

  for (uint8_t i = 0; i < BANGLA_STYLE_COUNT; i++) {
    const BanglaStyle &style = BANGLA_STYLES[i];

    tft.setTextColor(0x8410);                                 // grey
    tft.setCursor(MARGIN_X, lineY);
    tft.print(style.name);
    lineY += 12;

    if (backgrounds[i] != TFT_BLACK) {
      tft.fillRect(0, lineY - 3, tft.width(), style.h + 6, backgrounds[i]);
    }
    drawAlphaBitmap(style.alpha, style.w, style.h, MARGIN_X, lineY, colors[i], backgrounds[i]);
    lineY += style.h + 8;
  }
}

void loop() {
  pageBuiltIn();        delay(PAGE_MS);
  pageSans();           delay(PAGE_MS);
  pageSerif();          delay(PAGE_MS);
  pageMono();           delay(PAGE_MS);
  pageSmallAndClock();  delay(PAGE_MS);
  pageBangla();         delay(PAGE_MS);
}
