// Fibonacci64 Micro v2 with touch pads
// https://www.tindie.com/products/23597

#define HARDWARE_NAME "Fibonacci64 Micro"

#define DATA_PIN      A10
#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define NUM_LEDS      64

#define DEFAULT_BRIGHTNESS 63

const TouchPadConfig touchPads[] = {
  // pin, min,  max, x,   y
  { A0,   558, 1016, 255,   0 },
  { A1,   259, 1016,   0,   0 },
  { A2,   418, 1016,   0, 255 },
  { A3,   368, 1016, 255, 255 },
};

#include "../maps/fibonacci64.h"
