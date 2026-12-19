// The shared clock. The animation advances in fixed ticks, TICK_MS apart (see src/board.h), and a Tick holds everything the
// patterns depend on: its number (which gives the time), a random seed, the touched pads, the pattern
// and the brightness.
//
// Patterns must get time, randomness and touches only from here (tickMillis(), FastLED's random8() and beat
// functions, padTouched() and padPressed()), never from millis(), random() or the sensors. Then the same ticks
// always draw the same frames, and animations run at the same speed however long a frame takes to draw.
//
// Included by the .ino after FastLED and src/board.h, with USE_GET_MILLISECOND_TIMER defined so that FastLED's beat functions use
// get_millisecond_timer() below.

#pragma once

struct Tick {
  uint32_t number;
  uint32_t pads;       // one bit per touch pad, set while it's touched
  uint16_t seed;       // for FastLED's random numbers, during this tick
  uint8_t pattern;
  uint8_t brightness;
};

Tick tick;
uint32_t previousPads = 0;  // the touched pads in the tick before

// time since the first tick
uint32_t tickMillis() {
  return tick.number * TICK_MS;
}

// the clock for FastLED's beat functions
uint32_t get_millisecond_timer() {
  return tickMillis();
}

bool padTouched(uint8_t pad) {
  return tick.pads >> pad & 1;
}

// true for one tick, when a touch starts
bool padPressed(uint8_t pad) {
  return (tick.pads & ~previousPads) >> pad & 1;
}

// makes this the current tick
void startTick(const Tick& next) {
  previousPads = tick.pads;
  tick = next;
  random16_set_seed(tick.seed);
}

uint32_t lateTicks = 0;

// true when it's time for the next tick. After a tick that took too long, the following ones keep to
// the schedule, unless they're more than a tick behind: then the animation slows down instead of rushing to catch up.
bool tickDue() {
  static uint32_t dueMillis = 0;
  uint32_t now = millis();

  if ((int32_t)(now - dueMillis) < 0) return false;

  dueMillis += TICK_MS;
  if ((int32_t)(now - dueMillis) >= 0) {
    dueMillis = now + TICK_MS;
    lateTicks++;
  }
  return true;
}

// a new random seed for every tick, from the varying time between them
uint16_t nextSeed() {
  static uint32_t state = 0;
  state = (state + micros()) * 1664525 + 1013904223;
  return state >> 16;
}
