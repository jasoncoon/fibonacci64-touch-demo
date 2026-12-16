// Fibonacci64 Micro HDR: SK9822 LEDs (data + clock) with touch pads

#define HARDWARE_NAME "Fibonacci64 Micro HDR"

#define CLK_PIN       SCK   // A8 on the QT Py
#define DATA_PIN      MOSI  // A10 on the QT Py
#define LED_TYPE      SK9822
#define COLOR_ORDER   BGR
#define NUM_LEDS      64

#define DEFAULT_BRIGHTNESS 31

// same pads as the Micro, but the waves start from the opposite edge (y flipped)
const TouchPadConfig touchPads[] = {
  // pin, min,  max, x,   y
  { A0,   558, 1016, 255, 255 },
  { A1,   259, 1016,   0, 255 },
  { A2,   418, 1016,   0,   0 },
  { A3,   368, 1016, 255,   0 },
};

#include "../maps/fibonacci64.h"
