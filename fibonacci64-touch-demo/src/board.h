// Selects the hardware settings for the board being built.
//
// PlatformIO: each [env:...] in platformio.ini passes one BOARD_... flag,
//   e.g. `pio run -e f64_flower -t upload`.
// Arduino IDE: uncomment one BOARD_... line near the top of fibonacci64-touch-demo.ino.
//
// Each board file defines:
//   LED_TYPE, DATA_PIN, COLOR_ORDER, NUM_LEDS (and CLK_PIN for two-wire LEDs like SK9822/APA102)
//   touchPads[]: pin, calibration and XY position of each touch pad
//   and then includes its LED map (src/maps/...).
// It may also override any of the defaults at the bottom of this file,
// and add buttons with BUTTON_BRIGHTNESS_PIN / BUTTON_PATTERN_PIN (see src/buttons.h).

#pragma once

struct TouchPadConfig {
  uint8_t pin;
  uint16_t min;  // untouched reading, used to filter out noise (found with the Serial.print statements in handleTouch)
  uint16_t max;  // touched reading, used to decide when a pad is touched
  uint8_t x;     // where waves start from, in the 0-255 map coordinates
  uint8_t y;
};

#if defined(BOARD_F64_FLOWER)
  #include "boards/f64_flower.h"
#elif defined(BOARD_F64_FLOWER_HDR)
  #include "boards/f64_flower_hdr.h"
#elif defined(BOARD_F64_86MM_WS2812)
  #include "boards/f64_86mm_ws2812.h"
#elif defined(BOARD_F64_MICRO)
  #include "boards/f64_micro.h"
#elif defined(BOARD_F64_MICRO_HDR)
  #include "boards/f64_micro_hdr.h"
#elif defined(BOARD_F64_NANO)
  #include "boards/f64_nano.h"
#else
  // no board selected (e.g. Arduino IDE without a BOARD_... define)
  #include "boards/f64_86mm_ws2812.h"
#endif

// ---- defaults, used unless the board file defines its own ----

#ifndef MILLI_AMPS
  #define MILLI_AMPS 1400  // IMPORTANT: set the max milli-Amps of your power supply (4A = 4000mA)
#endif

#ifndef FRAMES_PER_SECOND
  #define FRAMES_PER_SECOND 120
#endif

#ifndef DEFAULT_BRIGHTNESS
  #define DEFAULT_BRIGHTNESS 31
#endif

// how much all LEDs fade each wave step (and each frame while no waves are running); higher makes the waves fade faster
#ifndef WAVE_FADE
  #define WAVE_FADE 30
#endif

// how far each wave's radius grows each step
#ifndef WAVE_SPEED
  #define WAVE_SPEED 8
#endif

// milliseconds between wave steps (each step grows the waves by WAVE_SPEED and fades by WAVE_FADE),
// so the waves keep the same speed however many are running; lower is faster
#ifndef WAVE_STEP_MS
  #define WAVE_STEP_MS 12
#endif

// brightness steps for the brightness button (BUTTON_BRIGHTNESS_PIN), in ascending order
#ifndef BRIGHTNESS_LEVELS
  #define BRIGHTNESS_LEVELS 15, 31, 63, 127, 255
#endif

// if defined, wave hues are picked from this many evenly spaced hues instead of any hue
// #define WAVE_HUE_STEPS 8
