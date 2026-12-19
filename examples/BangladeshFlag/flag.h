#pragma once
#include <Arduino.h>

// How a waving Bangladesh flag is rendered (used by both the big and the small flag)
struct WaveParams {
  int16_t w, h;        // cloth size in pixels
  int16_t margin;      // extra rows above and below the cloth for the wave
  float   amplitude;   // wave height at the free end (px)
  float   wavelength;  // px
  float   speed;       // radians per second, higher = faster wind
};

void initFlagShades();   // call once in setup()

// Draw one frame of a waving flag into buf (w x (h + 2*margin) pixels).
// buf must already hold the background: it shows wherever the cloth isn't.
// ramp 0..1 lets the wave grow from still to full.
void renderWavingFlag(uint16_t *buf, const WaveParams &p, float t, float ramp = 1.0f);

// Flag screen: pole, flag drawn left to right, then waving with FPS.
// Never returns: the flag waves forever.
void drawBangladeshFlag();
