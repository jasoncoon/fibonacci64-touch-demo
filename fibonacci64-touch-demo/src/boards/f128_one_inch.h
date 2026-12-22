// One Inch Fibonacci128 with three touch pads
// https://www.evilgeniuslabs.org/one-inch-fibonacci128

#define HARDWARE_NAME "One Inch Fibonacci128"

#define DATA_PIN      A10
#define LED_TYPE      WS2812B
#define COLOR_ORDER   GRB
#define NUM_LEDS      128

const TouchPadConfig touchPads[] = {
  // pin, x,   y
  { A3,  12,  74 },
  { A6, 108, 253 },
  { A7, 249,  88 },
};

#include "../maps/f128_one_inch.h"
