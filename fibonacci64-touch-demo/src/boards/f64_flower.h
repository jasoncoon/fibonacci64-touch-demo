// Fibonacci64 Flower with six touch pads
// Also the base for f64_flower_hdr.h, which sets its own name and LED settings first.

#ifndef HARDWARE_NAME
  #define HARDWARE_NAME "Fibonacci64 Flower"
#endif

#ifndef LED_TYPE
  #define DATA_PIN      A10
  #define LED_TYPE      WS2812B
  #define COLOR_ORDER   GRB
#endif

#define NUM_LEDS      64

#ifndef DEFAULT_BRIGHTNESS
  #define DEFAULT_BRIGHTNESS 127
#endif

// slower waves with long trails
#define WAVE_FADE      4
#define WAVE_SPEED     4

// brighter patterns
#define PATTERN_FADE   4

const TouchPadConfig touchPads[] = {
  // pin, x,   y
  { A0, 255, 151 },
  { A1, 228,  46 },
  { A2, 120,   0 },
  { A3,   0, 132 },
  { A6,  49, 238 },
  { A7, 122, 255 },
};

#include "../maps/f64_flower.h"
