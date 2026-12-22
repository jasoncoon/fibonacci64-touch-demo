// Soft round dots at any position, for the patterns that move dots around: an LED lights up by how near it is to each dot.

#pragma once

struct Dot {
  int16_t x, y;  // in the 0-255 map coordinates
  CRGB color;
};

#pragma GCC push_options
#pragma GCC optimize("O2")

// how near an LED has to be to light up, squared. The sizes were chosen for 128 LEDs; with fewer LEDs, which are further
// apart, they're larger, so the dots still always reach some.
constexpr int32_t reachSquared(int32_t reach) {
  return reach * reach * 128 / NUM_LEDS;
}

// adds the dots to the LEDs, fading out from their middles to their reach
void drawDots(const Dot* dots, uint8_t count, uint8_t reach) {
  const int32_t reach2 = reachSquared(reach);
  const uint32_t scale = 255ul * 65536 / reach2;  // so there's only this one division, which is slow on this chip
  const Dot* end = dots + count;

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int32_t x = coordsX[i], y = coordsY[i];
    for (const Dot* dot = dots; dot < end; dot++) {
      int32_t dx = x - dot->x, dy = y - dot->y;
      int32_t near = reach2 - dx * dx - dy * dy;
      if (near <= 0) continue;
      uint8_t bright = near * scale >> 16;
      leds[i] += CRGB(scale8(dot->color.r, bright), scale8(dot->color.g, bright), scale8(dot->color.b, bright));
    }
  }
}

#pragma GCC pop_options
