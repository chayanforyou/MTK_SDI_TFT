#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>

// FPS counter. Included by MTK_SDI_TFT.h, so no extra #include is needed.

// Where the FPS text goes
enum FPSPosition {
  FPS_TOP_LEFT,
  FPS_TOP_RIGHT,
  FPS_BOTTOM_LEFT,
  FPS_BOTTOM_RIGHT,
  FPS_CUSTOM,          // set with setPosition(x, y)
};

// Counts drawn frames and shows "FPS nnn" on the display, updated twice a second.
//
//   FPSCounter fps(tft);                                     // yellow on black, top-right
//   FPSCounter fps(tft, TFT_YELLOW, bg, FPS_BOTTOM_LEFT);    // any corner
//   fps.setPosition(100, 50);                                // or an exact x, y
//
//   fps.begin();
//   while (...) { draw a frame; fps.frame(); }
class FPSCounter {
public:
  FPSCounter(Adafruit_GFX &display,
             uint16_t color = 0xFFE0, uint16_t bg = 0x0000,   // yellow on black
             FPSPosition pos = FPS_TOP_RIGHT)
    : _display(display), _color(color), _bg(bg), _pos(pos) {}

  void setPosition(FPSPosition pos) { _pos = pos; }
  void setPosition(int16_t x, int16_t y) { _x = x; _y = y; _pos = FPS_CUSTOM; }

  void begin();
  void frame();                       // call once after each drawn frame

private:
  void show(uint32_t fps);

  Adafruit_GFX &_display;
  uint16_t      _color, _bg;
  FPSPosition   _pos;
  int16_t       _x = 0, _y = 0;       // used with FPS_CUSTOM
  uint32_t      _start  = 0;
  uint32_t      _frames = 0;
};
