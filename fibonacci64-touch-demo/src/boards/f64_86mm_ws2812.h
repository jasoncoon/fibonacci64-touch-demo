// Fibonacci64 86mm WS2812 with touch pads
// https://lectronz.com/products/fibonacci64-86mm-rgb

#define HARDWARE_NAME "Fibonacci64 86mm WS2812"

#define DATA_PIN      A10
#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define NUM_LEDS      64

// push buttons to ground
#define BUTTON_PATTERN_PIN    A2
#define BUTTON_BRIGHTNESS_PIN A3
#define DEFAULT_BRIGHTNESS    63

const TouchPadConfig touchPads[] = {
  // pin, x,   y
  { A0, 255,   0 },
  { A1,   0,   0 },
  { A6,   0, 255 },
  { A7, 255, 255 },
};

#include "../maps/fibonacci64.h"
