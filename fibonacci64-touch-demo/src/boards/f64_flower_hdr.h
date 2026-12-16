// Fibonacci64 Flower HDR: the Flower with SK9822-EC20 LEDs (data + clock) instead of WS2812B.
// Adds brightness and pattern buttons. Everything else (touch pads, map, waves) comes from f64_flower.h.

#define HARDWARE_NAME "Fibonacci64 Flower HDR"

#define CLK_PIN       SCK   // A8 on the QT Py
#define DATA_PIN      MOSI  // A10 on the QT Py
#define LED_TYPE      SK9822
#define COLOR_ORDER   BGR

// push buttons to ground
#define BUTTON_BRIGHTNESS_PIN 4  // A4 / SDA on the QT Py (the core has no A4 name)
#define BUTTON_PATTERN_PIN    5  // A5 / SCL

#include "f64_flower.h"
