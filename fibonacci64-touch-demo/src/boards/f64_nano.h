// Fibonacci64 Nano with touch pads

#define HARDWARE_NAME "Fibonacci64 Nano"

#define DATA_PIN      A10
#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define NUM_LEDS      64

#define DEFAULT_BRIGHTNESS 63

// pads at the middle of each edge
const TouchPadConfig touchPads[] = {
  // pin, x,   y
  { A0, 127,   0 },
  { A1,   0, 127 },
  { A2, 127, 255 },
  { A3, 255, 127 },
};

#include "../maps/fibonacci64.h"
