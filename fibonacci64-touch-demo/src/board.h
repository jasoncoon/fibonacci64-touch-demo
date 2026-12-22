// Selects the hardware settings for the board being built.
//
// PlatformIO: each [env:...] in platformio.ini passes one BOARD_... flag,
//   e.g. `pio run -e f64_flower -t upload`.
// Arduino IDE: uncomment one BOARD_... line near the top of fibonacci64-touch-demo.ino.
//
// Each board file defines:
//   LED_TYPE, DATA_PIN, COLOR_ORDER, NUM_LEDS (and CLK_PIN for two-wire LEDs like SK9822/APA102)
//   touchPads[]: pin and XY position of each touch pad
//   and then includes its LED map (src/maps/...).
// It may also override any of the defaults at the bottom of this file,
// and add buttons with BUTTON_BRIGHTNESS_PIN / BUTTON_PATTERN_PIN (see src/buttons.h).

#pragma once

struct TouchPadConfig {
  uint8_t pin;
  uint8_t x;  // where waves start from, in the 0-255 map coordinates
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
#elif defined(BOARD_F64_MICRO_HDR_WS2816)
  #include "boards/f64_micro_hdr_ws2816.h"
#elif defined(BOARD_F64_NANO)
  #include "boards/f64_nano.h"
#elif defined(BOARD_F128_ONE_INCH)
  #include "boards/f128_one_inch.h"
#elif defined(BOARD_F128_HDR_86MM)
  #include "boards/f128_hdr_86mm.h"
#else
  // no board selected (e.g. Arduino IDE without a BOARD_... define)
  #include "boards/f64_86mm_ws2812.h"
#endif

// ---- defaults, used unless the board file defines its own ----

// 1 for a board that's worn or mounted the other way up, such as a necklace that hangs from its USB-C port. It turns over
// the patterns that have an up and a down (Perlin Fire, vertical fire and rain); the others look the same either way.
#ifndef UPSIDE_DOWN
  #define UPSIDE_DOWN 0
#endif

#ifndef MILLI_AMPS
  #define MILLI_AMPS 1400  // IMPORTANT: set the max milli-Amps of your power supply (4A = 4000mA)
#endif

#ifndef DEFAULT_BRIGHTNESS
  #define DEFAULT_BRIGHTNESS 31
#endif

// milliseconds between ticks (see src/tick.h). Waves and patterns advance one step each tick, so changing this
// changes the speed of the waves, and how quickly everything fades
#ifndef TICK_MS
  #define TICK_MS 12
#endif

// how far each wave's radius grows each tick
// (more than 2 * waveThickness, in the .ino, would make the waves skip LEDs)
#ifndef WAVE_SPEED
  #define WAVE_SPEED 8
#endif

// how much all LEDs fade each tick while waves are running; higher makes the waves fade faster
#ifndef WAVE_FADE
  #define WAVE_FADE 30
#endif

// how much all LEDs fade each tick while no waves are running; higher makes the patterns dimmer
#ifndef PATTERN_FADE
  #define PATTERN_FADE 30
#endif

// brightness steps for the brightness button (BUTTON_BRIGHTNESS_PIN), in ascending order
#ifndef BRIGHTNESS_LEVELS
  #define BRIGHTNESS_LEVELS 15, 31, 63, 127, 255
#endif
