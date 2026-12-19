// Fibonacci64 Micro v2 with touch pads
// https://www.tindie.com/products/23597

#define HARDWARE_NAME "Fibonacci64 Micro"

#define DATA_PIN      A10
#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define NUM_LEDS      64

#define DEFAULT_BRIGHTNESS 63

const TouchPadConfig touchPads[] = {
  // pin, x,   y
  { A0, 255,   0 },
  { A1,   0,   0 },
  { A2,   0, 255 },
  { A3, 255, 255 },
};

#include "../maps/fibonacci64.h"
