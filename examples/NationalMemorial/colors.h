#pragma once
#include <Arduino.h>

// Bangladesh flag colours (RGB565 of #006A4E and #F42A41)
#define BD_GREEN  0x0349
#define BD_RED    0xF148

// Mix two RGB565 colours: a = 0 gives c0, a = 32 gives c1
inline uint16_t blend565(uint16_t c0, uint16_t c1, uint8_t a) {
  uint8_t ia = 32 - a;
  uint16_t r = (((c0 >> 11) & 0x1F) * ia + ((c1 >> 11) & 0x1F) * a) >> 5;
  uint16_t g = (((c0 >> 5)  & 0x3F) * ia + ((c1 >> 5)  & 0x3F) * a) >> 5;
  uint16_t b = (( c0        & 0x1F) * ia + ( c1        & 0x1F) * a) >> 5;
  return (r << 11) | (g << 5) | b;
}

// Make an RGB565 colour brighter (f > 1) or darker (f < 1)
inline uint16_t scale565(uint16_t c, float f) {
  int r = min(31, (int)(((c >> 11) & 0x1F) * f));
  int g = min(63, (int)(((c >> 5)  & 0x3F) * f));
  int b = min(31, (int)((c & 0x1F) * f));
  return (r << 11) | (g << 5) | b;
}
