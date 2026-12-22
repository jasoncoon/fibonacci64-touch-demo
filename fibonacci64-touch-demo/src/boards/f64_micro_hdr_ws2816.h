// Fibonacci64 Micro HDR WS2816: WS2816C-2020 LEDs (16 bits per color, one data line) with touch pads
// https://www.evilgeniuslabs.org/fibonacci64-micro-hdr-ws2816

#define HARDWARE_NAME "Fibonacci64 Micro HDR WS2816"

#define DATA_PIN      MOSI  // A10 on the QT Py
#define LED_TYPE      WS2816
#define COLOR_ORDER   GRB
#define NUM_LEDS      64

#define DEFAULT_BRIGHTNESS 31

// same pads as the Micro HDR
const TouchPadConfig touchPads[] = {
  // pin, x,   y
  { A0, 255, 255 },
  { A1,   0, 255 },
  { A2,   0,   0 },
  { A3, 255,   0 },
};

#include "../maps/fibonacci64.h"
