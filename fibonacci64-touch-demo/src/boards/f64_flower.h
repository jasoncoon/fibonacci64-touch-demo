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
#define WAVE_HUE_STEPS 8

const TouchPadConfig touchPads[] = {
  // pin, min,  max, x,   y
  { A0,   792, 1016, 255, 151 },
  { A1,   259, 1016, 228,  46 },
  { A2,   418, 1016, 120,   0 },
  { A3,   368, 1016,   0, 132 },
  { A6,   368, 1016,  49, 238 },
  { A7,   792, 1016, 122, 255 },
};

#include "../maps/f64_flower.h"
