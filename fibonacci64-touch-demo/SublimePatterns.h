// Vertical fire and rain, from the Fibonacci128 touch demo, with thanks to @AnjinMeili.
// Adapted from Sublime's demos (GPLv3), further adapted by Marc MERLIN:
// https://github.com/Intrinsically-Sublime/esp8266-fastled-webserver
//
// Both have an up and a down: see UPSIDE_DOWN in src/board.h.

#pragma once

// positions here go upward: y is 0 at the bottom and 255 at the top
void drawUprightDots(Dot* dots, uint8_t count, uint8_t reach) {
  if (UPSIDE_DOWN) {
    for (uint8_t i = 0; i < count; i++) dots[i].y = 255 - dots[i].y;
  }
  drawDots(dots, count, reach);
}

// embers rising from the bottom, cooling as they go
void verticalFire() {
  struct Ember {
    int16_t x, y;
    uint8_t heat;  // 0: not in use
    int8_t drift;
  };
  static Ember embers[16];
  Dot dots[ARRAY_SIZE(embers)];
  uint8_t count = 0;

  fadeToBlackBy(leds, NUM_LEDS, 50);

  for (Ember& ember : embers) {
    if (ember.heat > 0) {
      ember.y += random8(3, 7);
      ember.x += ember.drift;
      ember.heat = qsub8(ember.heat, random8(1, 5));
      if (ember.y > 280 || ember.heat < 30) ember.heat = 0;
    } else if (random8() < 60) {
      ember.x = random8(60, 196);
      ember.y = random8(0, 30);
      ember.heat = random8(200, 255);
      ember.drift = random8(3) - 1;
    }
    if (ember.heat > 0) dots[count++] = Dot { ember.x, ember.y, ColorFromPalette(HeatColors_p, ember.heat, ember.heat) };
  }

  drawUprightDots(dots, count, 20);
}

// green drops falling from the top, like in The Matrix
void matrixRain() {
  struct Drop {
    int16_t x, y;
    uint8_t brightness;  // 0: not in use
  };
  static Drop drops[16];
  Dot dots[ARRAY_SIZE(drops)];
  uint8_t count = 0;

  fadeToBlackBy(leds, NUM_LEDS, 60);

  for (Drop& drop : drops) {
    if (drop.brightness > 0) {
      drop.y -= 5;
      drop.brightness = qsub8(drop.brightness, 2);
      if (drop.y < 0 || drop.brightness < 40) drop.brightness = 0;
    } else if (random8() < 40) {
      drop.x = random8();
      drop.y = 255 + random8(20);
      drop.brightness = random8(180, 255);
    }
    if (drop.brightness > 0) dots[count++] = Dot { drop.x, drop.y, CRGB(0, drop.brightness, scale8(drop.brightness, 40)) };
  }

  drawUprightDots(dots, count, 15);
}
