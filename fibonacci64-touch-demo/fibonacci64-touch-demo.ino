/*
   Fibonacci64 Touch Demo: https://github.com/jasoncoon/fibonacci64-touch-demo
   Copyright (C) 2021 Jason Coon

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <FastLED.h>  // https://github.com/FastLED/FastLED
#include "Adafruit_FreeTouch.h" //https://github.com/adafruit/Adafruit_FreeTouch
// 64 bytes is one flash row, so each save erases one row (the library default, 1024 bytes, is five)
#define EEPROM_EMULATION_SIZE 64
#include <FlashStorage_SAMD.h> // https://github.com/khoih-prog/FlashStorage_SAMD

#include "GradientPalettes.h"

FASTLED_USING_NAMESPACE

#define ARRAY_SIZE(A) (sizeof(A) / sizeof((A)[0]))

// Pick the hardware. PlatformIO sets this from the env in platformio.ini (e.g. `pio run -e f64_flower`).
// Arduino IDE: uncomment one line (with no line uncommented, the 86mm WS2812 board is built):
// #define BOARD_F64_86MM_WS2812
// #define BOARD_F64_FLOWER
// #define BOARD_F64_FLOWER_HDR
// #define BOARD_F64_MICRO
// #define BOARD_F64_MICRO_HDR
// #define BOARD_F64_NANO

#include "src/board.h"

CRGB leds[NUM_LEDS];

uint8_t brightness = DEFAULT_BRIGHTNESS;

const uint8_t touchPointCount = ARRAY_SIZE(touchPads);

Adafruit_FreeTouch touchSensors[touchPointCount];

// minimum and maximum values for each touch pad, starting from the board's calibration
// and widened as new readings arrive
uint16_t touchMin[touchPointCount];
uint16_t touchMax[touchPointCount];

// raw capacitive touch sensor readings
uint16_t touchRaw[touchPointCount];

// capacitive touch sensor readings, mapped/scaled one one byte each (0-255)
uint8_t touch[touchPointCount];

boolean activeWaves = false;

// Forward declarations of an array of cpt-city gradient palettes, and
// a count of how many there are.
extern const TProgmemRGBGradientPaletteRef gGradientPalettes[];

uint8_t gCurrentPaletteNumber = 0;

CRGBPalette16 gCurrentPalette( CRGB::Black);
CRGBPalette16 gTargetPalette( gGradientPalettes[0] );

// ten seconds per color palette makes a good demo
// 20-120 is better for deployment
uint8_t secondsPerPalette = 10;

static uint8_t hue = 0;

#include "Patterns.h"

typedef void (*SimplePatternList[])();
SimplePatternList patterns = { colorWavesFibonacci, prideFibonacci, outwardPalettes, rotatingPalettes, outwardRainbow, rotatingRainbow };

uint8_t currentPatternIndex = 0;
const uint8_t patternCount = ARRAY_SIZE(patterns);

#include "src/settings.h"
#include "src/buttons.h"

void setup() {
  Serial.begin(115200);
  //  delay(3000);

  Serial.println(HARDWARE_NAME);

  // saved pattern and brightness, before the brightness is given to FastLED below
  loadSettings();

  for (uint8_t i = 0; i < touchPointCount; i++) {
    touchSensors[i] = Adafruit_FreeTouch(touchPads[i].pin, OVERSAMPLE_4, RESISTOR_0, FREQ_MODE_NONE);
    touchMin[i] = touchPads[i].min;
    touchMax[i] = touchPads[i].max;

    if (!touchSensors[i].begin()) {
      Serial.print("Failed to begin qt on touch pad ");
      Serial.println(i);
    }
  }

#ifdef CLK_PIN
  FastLED.addLeds<LED_TYPE, DATA_PIN, CLK_PIN, COLOR_ORDER>(leds, NUM_LEDS);
#else
  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS);
#endif
  FastLED.setDither(true);
  FastLED.setCorrection(TypicalSMD5050);
  FastLED.setBrightness(brightness);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MILLI_AMPS);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.show();

  FastLED.setBrightness(brightness);

  setupButtons();
}

void loop() {
  // Add entropy to random number generator; we use a lot of it.
  random16_add_entropy(random(256));

  handleTouch();
  handleButtons();
  handleSettings();

  // change to a new cpt-city gradient palette
  EVERY_N_SECONDS( secondsPerPalette ) {
    gCurrentPaletteNumber = addmod8( gCurrentPaletteNumber, 1, gGradientPaletteCount);
    gTargetPalette = gGradientPalettes[ gCurrentPaletteNumber ];
  }

  EVERY_N_MILLISECONDS(40) {
    // slowly blend the current palette to the next
    nblendPaletteTowardPalette( gCurrentPalette, gTargetPalette, 8);
  }
  
  EVERY_N_MILLIS(30) {
    hue++;
  }

  if (!activeWaves) {
    patterns[currentPatternIndex]();
  }

  touchDemo();

  // insert a delay to keep the framerate modest
  FastLED.delay(1000 / FRAMES_PER_SECOND);
}

bool touchChanged = true;

void handleTouch() {
  for (uint8_t i = 0; i < touchPointCount; i++) {
    touchRaw[i] = touchSensors[i].measure();

    // // uncomment to display raw touch values in the serial monitor/plotter
    //    Serial.print(touchRaw[i]);
    //    Serial.print(" ");

    if (touchRaw[i] < touchMin[i]) {
      touchMin[i] = touchRaw[i];
      touchChanged = true;
    }

    if (touchRaw[i] > touchMax[i]) {
      touchMax[i] = touchRaw[i];
      touchChanged = true;
    }

    touch[i] = map(touchRaw[i], touchMin[i], touchMax[i], 0, 255);

    // // uncomment to display mapped/scaled touch values in the serial monitor/plotter
    //    Serial.print(touch[i]);
    //    Serial.print(" ");
  }

  // // uncomment to display raw and/or mapped/scaled touch values in the serial monitor/plotter
  //  Serial.println();

  // uncomment to display raw, scaled, min, max touch values in the serial monitor/plotter
  //  if (touchChanged) {
  //    for (uint8_t i = 0; i < touchPointCount; i++) {
  //      Serial.print(touchRaw[i]);
  //      Serial.print(" ");
  //      Serial.print(touch[i]);
  //      Serial.print(" ");
  //      Serial.print(touchMin[i]);
  //      Serial.print(" ");
  //      Serial.print(touchMax[i]);
  //      Serial.print(" ");
  //    }
  //
  //    Serial.println();
  //
  //    touchChanged = false;
  //  }
}

// how far a wave's ring reaches on each side of its radius, in the 0-255 map coordinates
const uint8_t waveThickness = 4;

// adds a wave's color to every LED near the circle of the given radius around x0,y0:
// boosted (color * 8, saturating) within waveThickness of the circle, and a faint edge one unit further out.
// Comparing squared distances avoids square roots, so a wave costs one pass over the LEDs.
void drawRing(uint8_t x0, uint8_t y0, uint16_t radius, const CRGB& color) {
  int32_t inner = max((int32_t)radius - waveThickness, (int32_t)0);
  int32_t outer = (int32_t)radius + waveThickness;
  int32_t edgeInner = max(inner - 1, (int32_t)0);
  int32_t edgeOuter = outer + 1;

  inner *= inner;
  outer *= outer;
  edgeInner *= edgeInner;
  edgeOuter *= edgeOuter;

  CRGB boosted = color * 8;

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int32_t dx = (int32_t)coordsX[i] - x0;
    int32_t dy = (int32_t)coordsY[i] - y0;
    int32_t d2 = dx * dx + dy * dy;

    if (d2 < edgeInner || d2 > edgeOuter) continue;

    // add to the color instead of just setting it so that overlapping waves blend
    // (FastLED keeps each channel from overflowing past 255)
    if (d2 >= inner && d2 <= outer) leds[i] += boosted;
    else leds[i] += color;
  }
}

const uint8_t waveCount = 8;

// each touch pad starts its own wave, so there must be at least one wave per pad
static_assert(ARRAY_SIZE(touchPads) <= waveCount, "more touch pads than waves");

// track the XY coordinates and radius of each wave
uint16_t waveRadii[waveCount];
uint8_t waveX[waveCount];
uint8_t waveY[waveCount];
CRGB waveColor[waveCount];

const uint16_t maxRadius = 512;

void touchDemo() {
  for (uint8_t i = 0; i < touchPointCount; i++) {
    // start new waves when there's a new touch
    if (touch[i] > 127 && waveRadii[i] == 0) {
      waveRadii[i] = 32;
      waveX[i] = touchPads[i].x;
      waveY[i] = touchPads[i].y;
#ifdef WAVE_HUE_STEPS
      waveColor[i] = CHSV(random(WAVE_HUE_STEPS) * (256 / WAVE_HUE_STEPS), 255, 255);
#else
      waveColor[i] = CHSV(random(256), 255, 255);
#endif
    }
  }

  // waves grow and fade one step every WAVE_STEP_MS while any are active, so their speed
  // doesn't depend on the frame rate or on how many waves are running;
  // between steps, leave the LEDs as they are (a new wave starts on the next step)
  static uint32_t lastStepMillis = 0;
  uint32_t now = millis();
  if (activeWaves) {
    if (now - lastStepMillis < WAVE_STEP_MS) return;
    // keep to the schedule, unless a slow frame left it more than a step behind
    lastStepMillis = (now - lastStepMillis < 2 * WAVE_STEP_MS) ? lastStepMillis + WAVE_STEP_MS : now;
  } else {
    lastStepMillis = now;
  }

  // fade all of the LEDs a small amount each step
  // increasing this number makes the waves fade faster
  fadeToBlackBy(leds, NUM_LEDS, WAVE_FADE);

  activeWaves = false;

  for (uint8_t i = 0; i < waveCount; i++)
  {
    // increment the radius if it's already been set in motion
    if (waveRadii[i] > 0 && waveRadii[i] < maxRadius) waveRadii[i] = waveRadii[i] + WAVE_SPEED;

    // reset waves already at max
    if (waveRadii[i] >= maxRadius) {
      activeWaves = true;
      waveRadii[i] = 0;
    }

    if (waveRadii[i] == 0)
      continue;

    activeWaves = true;

    // draw waves starting from each touch pad
    drawRing(waveX[i], waveY[i], waveRadii[i], waveColor[i]);
  }
}
