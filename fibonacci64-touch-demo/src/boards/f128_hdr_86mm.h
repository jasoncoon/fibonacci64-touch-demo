// Fibonacci128 HDR 86mm: SK9822 LEDs (data + clock) with four touch pads and two buttons

#define HARDWARE_NAME "Fibonacci128 HDR 86mm"

#define CLK_PIN       SCK   // A8 on the QT Py
#define DATA_PIN      MOSI  // A10 on the QT Py
#define LED_TYPE      SK9822
#define COLOR_ORDER   BGR
#define NUM_LEDS      128

// push buttons to ground
#define BUTTON_BRIGHTNESS_PIN 4  // A4 / SDA on the QT Py (the core has no A4 name)
#define BUTTON_PATTERN_PIN    5  // A5 / SCL
#define BRIGHTNESS_LEVELS     16, 32, 64, 96
#define DEFAULT_BRIGHTNESS    64

const TouchPadConfig touchPads[] = {
  // pin, x,   y
  { A0, 228,  29 },
  { A1,  29,  29 },
  { A2,  29, 231 },
  { A3, 228, 231 },
};

#include "../maps/f128_hdr_86mm.h"
