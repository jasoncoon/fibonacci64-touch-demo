// Goggles: two Fibonacci64 boards chained, one per eye, both showing the same image.

#define HARDWARE_NAME "Fibonacci64 Goggles"

#define DATA_PIN      A10
#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define NUM_LEDS      64   // LEDs per eye; patterns and waves draw these
#define LED_COPIES    2    // eyes on the chain, each a copy of the first

#define DEFAULT_BRIGHTNESS 63

const TouchPadConfig touchPads[] = {
  // pin, min,  max, x,   y
  { A0,   558, 1016, 255,   0 },
  { A1,   259, 1016,   0,   0 },
  { A2,   418, 1016,   0, 255 },
  { A3,   368, 1016, 255, 255 },
};

#include "../maps/fibonacci64.h"
