// Patterns that follow the LEDs' Fibonacci order and spiral arms, from the Fibonacci128 touch demo.
// With thanks to @AnjinMeili.

#pragma once

// A bright pulse on each spiral arm, moving out and back, one arm after another. The number of arms changes every
// 12 seconds.
void fibonacciChase() {
  static const uint8_t armOptions[] = { 5, 8, 13, 3 };  // Fibonacci numbers, so the arms follow the LEDs' spirals
  static uint8_t option = 0;
  static uint8_t chaseHue = 0;

  EVERY_N_SECONDS(12) { option = (option + 1) % ARRAY_SIZE(armOptions); }

  fadeToBlackBy(leds, NUM_LEDS, 80);

  uint8_t arms = armOptions[option];
  uint8_t armSpacing = 256 / arms;
  uint8_t armLength = (NUM_LEDS + arms - 1) / arms;  // rounded up, to reach the last LEDs at the edge

  for (uint8_t arm = 0; arm < arms; arm++) {
    uint8_t armPhase = arm * armSpacing;
    int16_t pulse = beatsin8(20, 0, armLength - 1, 0, armPhase);

    for (uint8_t place = 0; place < armLength; place++) {
      uint16_t led = arm + place * arms;
      if (led >= NUM_LEDS) break;
      uint8_t distance = abs(place - pulse);
      if (distance >= 5) continue;
      leds[fibonacciToPhysical[led]] += ColorFromPalette(gCurrentPalette, chaseHue + armPhase + place * 4, 255 - distance * 50);
    }
  }

  EVERY_N_MILLISECONDS(20) { chaseHue++; }
}

// Like the seeds of a sunflower: each LED's hue is the golden angle (137.5 degrees) further than the one before it, which
// brings out the spiral arms as bands of color. Two waves, with 5 and 8 arms, move along them in opposite directions, at
// speeds that never line up. It's bright where both of them are.
void phyllotaxisBloom() {
  const uint8_t goldenAngle = 98;  // 137.5 degrees, of 256 for a full turn

  uint32_t ms = tickMillis();
  uint8_t outward = ms / 8, inward = ms / 13, turn = ms / 80;

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t place = physicalToFibonacci[i];
    uint8_t bright = scale8(sin8(place * 5 - outward), sin8(place * 8 + inward));
    bright = qadd8(bright, 15);                      // the dark parts still glow a little
    uint8_t saturation = 255 - scale8(bright, 80);   // and the brightest are whiter
    leds[i] = CHSV(place * goldenAngle + turn, saturation, bright);
  }
}
