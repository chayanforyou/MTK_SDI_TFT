#pragma once
#include <Arduino.h>

// Animated robot eyes: two rounded rectangles that look around, blink and
// change shape with the mood. See eyes.cpp for the settings.

bool beginEyes();     // allocates the drawing buffer; false if there is not enough memory
void updateEyes();    // draws one frame; call it again and again from loop()
