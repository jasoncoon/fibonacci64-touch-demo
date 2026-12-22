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

// FastLED's beat functions use the ticks' clock (see src/tick.h)
#define USE_GET_MILLISECOND_TIMER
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
// #define BOARD_F64_MICRO_HDR_WS2816
// #define BOARD_F64_NANO
// #define BOARD_F128_ONE_INCH
// #define BOARD_F128_HDR_86MM

// Uncomment if the board is worn or mounted with its USB-C port at the top, so fire still burns upward:
// #define UPSIDE_DOWN 1

// Uncomment to print timing and touch readings over serial (see src/debug.h):
// #define F64_DEBUG

#include "src/board.h"
#include "src/tick.h"

CRGB leds[NUM_LEDS];

uint8_t brightness = DEFAULT_BRIGHTNESS;

const uint8_t touchPointCount = ARRAY_SIZE(touchPads);

#include "src/touch.h"

boolean activeWaves = false;

// Forward declarations of an array of cpt-city gradient palettes, and
// a count of how many there are.
extern const TProgmemRGBGradientPaletteRef gGradientPalettes[];

CRGBPalette16 gCurrentPalette( gGradientPalettes[0] );
CRGBPalette16 gTargetPalette( gGradientPalettes[0] );

// ten seconds per color palette makes a good demo
// 20-120 is better for deployment
const uint8_t secondsPerPalette = 10;

uint8_t hue = 0;

#include "Patterns.h"
#include "NoisePatterns.h"
#include "PixelblazePatterns.h"
#include "Dots.h"
#include "FibonacciPatterns.h"
#include "SublimePatterns.h"
#include "AuroraPatterns.h"

typedef void (*SimplePattern)();
const SimplePattern patterns[] = {
  colorWavesFibonacci,
  prideFibonacci,
  perlinFire,
  coronalMassEjection,
  polarNoise,
  driftingNoise,
  outwardPalettes,
  rotatingPalettes,
  outwardRainbow,
  rotatingRainbow,
  cube,
  fibonacciChase,
  dotWave,
  verticalFire,
  matrixRain,
  phyllotaxisBloom,
  incrementalDrift,
  incrementalDrift2,
  pendulumWave,
};

// patterns that use the touch pads themselves, instead of the touch waves
bool patternUsesTouches(SimplePattern pattern) {
  return pattern == polarNoise || pattern == driftingNoise || pattern == coronalMassEjection;
}

uint8_t currentPatternIndex = 0;
const uint8_t patternCount = ARRAY_SIZE(patterns);

#include "src/settings.h"
#include "src/buttons.h"

#ifdef F64_DEBUG
  #include "src/debug.h"
#else
  void debugTick(uint32_t, uint32_t, uint32_t) {}
#endif

void setup() {
  Serial.begin(115200);
  //  delay(3000);

  Serial.println(HARDWARE_NAME);

  // saved pattern and brightness, before the brightness is given to FastLED below
  loadSettings();

#ifdef CLK_PIN
  FastLED.addLeds<LED_TYPE, DATA_PIN, CLK_PIN, COLOR_ORDER>(leds, NUM_LEDS);
#else
  FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS);
#endif
  FastLED.setDither(false);  // FastLED only dithers at 100 frames per second or more
  FastLED.setCorrection(TypicalSMD5050);
  FastLED.setBrightness(brightness);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MILLI_AMPS);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.show();

  setupTouch();
  setupButtons();
  noiseSetup();
}

void loop() {
  handleButtons();
  handleSettings();

  if (!tickDue()) return;

  uint32_t start = micros();
  readTouch();

  uint32_t touchEnd = micros();
  startTick(Tick { tick.number + 1, touchedPads, nextSeed(), currentPatternIndex, brightness });
  updateColors();
  drawPattern();

  uint32_t drawEnd = micros();
  FastLED.setBrightness(tick.brightness);
  FastLED.show();

  debugTick(touchEnd - start, drawEnd - touchEnd, micros() - drawEnd);
}

// the hue and color palette that the patterns use
void updateColors() {
  hue = tickMillis() / 30;

  // change to a new cpt-city gradient palette
  gTargetPalette = gGradientPalettes[tickMillis() / 1000 / secondsPerPalette % gGradientPaletteCount];

  // slowly blend the current palette to the next
  if (tick.number % 3 == 0) nblendPaletteTowardPalette(gCurrentPalette, gTargetPalette, 8);
}

void drawPattern() {
  static uint8_t previousPattern = 255;
  SimplePattern pattern = patterns[tick.pattern];

  if (patternUsesTouches(pattern)) {
    // it starts without any ripples, swirls or pulls from before, and with the touch waves stopped, so they don't
    // come back in the next pattern
    if (tick.pattern != previousPattern) {
      resetNoise();
      resetCme();
      stopTouchWaves();
    }
    pattern();
  } else {
    if (!activeWaves) pattern();
    touchWaves();
  }

  previousPattern = tick.pattern;
}

const uint8_t waveCount = 8;

// each touch pad starts its own wave, so there must be at least one wave per pad
static_assert(ARRAY_SIZE(touchPads) <= waveCount, "more touch pads than waves");

// track the XY coordinates and radius of each wave
uint16_t waveRadii[waveCount];
uint8_t waveX[waveCount];
uint8_t waveY[waveCount];
uint8_t waveHue[waveCount];
CRGB waveColor[waveCount];

// the hue of the newest wave, and whether there has been one yet
uint8_t lastWaveHue = 0;
bool anyWaveYet = false;

const uint16_t maxRadius = 512;

// how far a wave's ring reaches on each side of its radius, in the 0-255 map coordinates
const uint8_t waveThickness = 5;
static_assert(WAVE_SPEED <= 2 * waveThickness, "waves this fast would skip LEDs");

// how white waves turn where they cross, 0-255. Colors that are already at full brightness can't add up to anything
// brighter, so without this, crossing waves of similar colors wouldn't show.
const uint8_t waveCrossingWhite = 128;

// a random hue for a new wave, from the middle of the widest gap between the hues in use: those of the waves still
// moving, and the newest wave's even after it's gone
uint8_t newWaveHue() {
  uint8_t inUse[waveCount + 1], count = 0;
  if (anyWaveYet) inUse[count++] = lastWaveHue;
  for (uint8_t i = 0; i < waveCount; i++) {
    if (waveRadii[i] > 0) inUse[count++] = waveHue[i];
  }
  if (count == 0) return random8();

  uint16_t widest = 0;
  uint8_t start = 0;
  for (uint8_t i = 0; i < count; i++) {
    uint16_t gap = 256;  // up to the next hue in use, around the color wheel
    for (uint8_t j = 0; j < count; j++) {
      uint8_t ahead = inUse[j] - inUse[i];
      if (ahead > 0 && ahead < gap) gap = ahead;
    }
    if (gap > widest) {
      widest = gap;
      start = inUse[i];
    }
  }
  return start + widest * 3 / 8 + random8(widest / 4 + 1);
}

// a hue with its brightest channel at 255, so waves are as bright as they can be without changing color
CRGB waveColorFor(uint8_t hue) {
  CRGB color = CHSV(hue, 255, 255);
  uint8_t brightest = max(color.r, max(color.g, color.b));
  for (uint8_t c = 0; c < 3; c++) color[c] = color[c] * 255 / brightest;
  return color;
}

// draws every wave: the LEDs within waveThickness of each wave's circle take its color. Where waves cross, their
// colors add up, and whatever goes past full brightness turns the color toward white instead of changing its hue.
// This checks every wave for every LED, each tick, so it compares squared distances to avoid square roots.
void drawWaves() {
  struct MovingWave {
    int32_t x, y;
    int32_t inner;   // the squared distance to the inside of the ring,
    uint32_t width;  // and from there to the outside
    CRGB color;
  };
  MovingWave moving[waveCount];
  MovingWave* end = moving;

  for (uint8_t i = 0; i < waveCount; i++) {
    if (waveRadii[i] == 0) continue;
    int32_t inner = max((int32_t)waveRadii[i] - waveThickness, (int32_t)0);
    int32_t outer = (int32_t)waveRadii[i] + waveThickness;
    end->x = waveX[i];
    end->y = waveY[i];
    end->inner = inner * inner;
    end->width = outer * outer - inner * inner;
    end->color = waveColor[i];
    end++;
  }
  if (end == moving) return;

  for (uint16_t led = 0; led < NUM_LEDS; led++) {
    int32_t x = coordsX[led], y = coordsY[led];
    uint32_t r = 0, g = 0, b = 0;

    for (const MovingWave* wave = moving; wave < end; wave++) {
      int32_t dx = x - wave->x, dy = y - wave->y;
      // inside the inner edge wraps around to a large number, so one comparison checks both edges
      if ((uint32_t)(dx * dx + dy * dy - wave->inner) > wave->width) continue;
      r += wave->color.r;
      g += wave->color.g;
      b += wave->color.b;
    }

    if ((r | g | b) == 0) continue;

    uint32_t brightest = max(r, max(g, b));
    if (brightest > 255) {
      uint8_t white = scale8(min(brightest - 255, (uint32_t)255), waveCrossingWhite);
      r = r * 255 / brightest;
      g = g * 255 / brightest;
      b = b * 255 / brightest;
      r += scale8(255 - r, white);
      g += scale8(255 - g, white);
      b += scale8(255 - b, white);
    }

    // the brighter of each channel, not the sum: a wave stays on an LED for more than one tick, and adding it to
    // itself would change its color
    leds[led] |= CRGB(r, g, b);
  }
}

// the pattern comes back once the last wave's trail has faded to this level, 0-255
const uint8_t waveTrailDone = 8;

bool waveTrailsLit() {
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    if (leds[i].r > waveTrailDone || leds[i].g > waveTrailDone || leds[i].b > waveTrailDone) return true;
  }
  return false;
}

void touchWaves() {
  for (uint8_t i = 0; i < touchPointCount; i++) {
    // start new waves when there's a new touch
    if (padTouched(i) && waveRadii[i] == 0) {
      uint8_t newHue = newWaveHue();  // before this wave counts as moving
      waveRadii[i] = 32;
      waveX[i] = touchPads[i].x;
      waveY[i] = touchPads[i].y;
      waveHue[i] = lastWaveHue = newHue;
      waveColor[i] = waveColorFor(newHue);
      anyWaveYet = true;
    }
  }

  // fade all of the LEDs a small amount each tick
  fadeToBlackBy(leds, NUM_LEDS, activeWaves ? WAVE_FADE : PATTERN_FADE);

  bool wereActive = activeWaves;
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
  }

  // after the last wave, let its trail fade before the pattern comes back
  if (wereActive && !activeWaves) activeWaves = waveTrailsLit();

  drawWaves();
}

void stopTouchWaves() {
  memset(waveRadii, 0, sizeof(waveRadii));
  activeWaves = false;
}
