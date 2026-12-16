// Fibonacci64 Nano with touch pads

#define HARDWARE_NAME "Fibonacci64 Nano"

#define DATA_PIN      A10
#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define NUM_LEDS      64

#define DEFAULT_BRIGHTNESS 63

// pads at the middle of each edge
const TouchPadConfig touchPads[] = {
  // pin, min,  max, x,   y
  { A0,   558, 1016, 127,   0 },
  { A1,   259, 1016,   0, 127 },
  { A2,   418, 1016, 127, 255 },
  { A3,   368, 1016, 255, 127 },
};

#include "../maps/fibonacci64.h"
