#include "MTK_SDI_FPS.h"

#define FPS_UPDATE_MS 500
#define FPS_MARGIN    4     // gap from the screen edges

void FPSCounter::begin() {
  _start  = millis();
  _frames = 0;
}

void FPSCounter::frame() {
  _frames++;
  uint32_t now = millis();
  if (now - _start >= FPS_UPDATE_MS) {
    show(_frames * 1000 / (now - _start));
    _start  = now;
    _frames = 0;
  }
}

void FPSCounter::show(uint32_t fps) {
  char buf[12];
  snprintf(buf, sizeof(buf), "FPS %3lu", (unsigned long)fps);   // fixed width: no leftover digits

  // Text size 1: each character is 6 x 8 pixels
  int16_t w = 6 * strlen(buf), h = 8;
  int16_t left   = FPS_MARGIN,                         top    = FPS_MARGIN;
  int16_t right  = _display.width() - w - FPS_MARGIN,  bottom = _display.height() - h - FPS_MARGIN;

  int16_t x, y;
  switch (_pos) {
    case FPS_TOP_LEFT:     x = left;  y = top;    break;
    case FPS_TOP_RIGHT:    x = right; y = top;    break;
    case FPS_BOTTOM_LEFT:  x = left;  y = bottom; break;
    case FPS_BOTTOM_RIGHT: x = right; y = bottom; break;
    default:               x = _x;    y = _y;     break;   // FPS_CUSTOM
  }

  _display.setTextSize(1);
  _display.setTextColor(_color, _bg);   // background colour erases the old number
  _display.setCursor(x, y);
  _display.print(buf);
}
