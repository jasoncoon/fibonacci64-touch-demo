// Clouds of color that drift and morph: driftingNoise() and polarNoise(), ported from the CycloHex touch demo.
//
// Touching a pad sends out a ripple that shifts the colors as it passes. Holding it also winds the colors around it up
// into a swirl, which springs back when it's let go. Both work by moving the place, or the color, that each LED looks
// up, so they bend whatever is there. They also brighten it a little. These patterns use the pads themselves, instead
// of the touch waves.
//
// The noise is like Perlin's: a grid with a slope in a random direction at each corner, blended in between. The slopes
// turn slowly, each at its own speed, which makes the clouds morph. All the LEDs share a few directions, worked out once
// per tick, which makes this several times faster than FastLED's 3D noise.
//
// Positions are in noise units, from the middle of the map: the map is 576 across, both ways. Every board's
// map fills the same space, whatever its size or number of LEDs, so the sizes below are all set by the map, not by
// millimeters.

#pragma once

// the size of the clouds: one step of the noise grid, about 70% of the map across
#define NOISE_CELL 400

#define NOISE_SLOPES 32

const int16_t swirlReach = 320;          // how far from the pad
const int16_t swirlMost = 960;           // 1024 is one full turn at the pad
const uint8_t swirlStartTicks = 17;      // a touch shorter than this (0.2 s) only sends a ripple

const uint8_t rippleCount = 8;           // at once. The oldest one makes way for a new one.
const uint8_t rippleGrowth = 10;         // each tick
const int16_t rippleWidth = 200;
const int16_t rippleReach = 1680;        // how far it gets, fading all the way

struct NoiseState {
  int16_t swirl[touchPointCount], swirlSpeed[touchPointCount];
  uint16_t rippleRadius[rippleCount];    // 0: not in use
  uint8_t ripplePad[rippleCount];
  uint8_t heldTicks[touchPointCount];
};

NoiseState noiseState;

// each LED's distance from the middle, and its angle (65536 for a full turn)
uint16_t noiseRadius[NUM_LEDS];
uint16_t noiseTurn[NUM_LEDS];
int16_t noiseMiddleX, noiseMiddleY;      // from the corner of the map

int8_t noiseSlopeX[NOISE_SLOPES], noiseSlopeY[NOISE_SLOPES];

int16_t noiseSines[256 + 64 + 1];        // a full turn and a quarter (so it has cosines too), times 1024

// 16-bit angles, like FastLED's sin16() and cos16(), which take several times longer
inline int32_t noiseSine(uint16_t angle, uint8_t quarter = 0) {
  const int16_t* at = noiseSines + (angle >> 8) + quarter;
  return at[0] + ((at[1] - at[0]) * (angle & 0xFF) >> 8);
}
inline int32_t noiseCosine(uint16_t angle) { return noiseSine(angle, 64); }

// map units (0-255) to noise units (0-576)
int16_t noiseMap(uint16_t v) { return v * 2313ul >> 10; }

// the angle of (x, y), 65536 for a full turn, within half a degree
uint16_t noiseAngle(int32_t x, int32_t y) {
  uint32_t ax = abs(x), ay = abs(y);
  if ((ax | ay) == 0) return 0;
  bool steep = ay > ax;
  int32_t ratio = steep ? (ax << 12) / ay : (ay << 12) / ax;                  // 0-1, times 4096
  int32_t angle = ratio * (8192 + (2847 * (4096 - ratio) >> 12)) >> 12;       // up to an eighth of a turn
  if (steep) angle = 16384 - angle;
  if (x < 0) angle = 32768 - angle;
  return y < 0 ? -angle : angle;
}

void noiseSetup() {
  uint32_t sumX = 0, sumY = 0;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    sumX += noiseMap(coordsX[i]);
    sumY += noiseMap(coordsY[i]);
  }
  noiseMiddleX = sumX / NUM_LEDS;
  noiseMiddleY = sumY / NUM_LEDS;

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int32_t x = noiseMap(coordsX[i]) - noiseMiddleX, y = noiseMap(coordsY[i]) - noiseMiddleY;
    // the square root, rounded (sqrt16() only goes to 65535)
    uint32_t squared = x * x + y * y, root = 0;
    while ((root + 1) * (root + 1) <= squared) root++;
    noiseRadius[i] = root + (squared - root * root > root);
    noiseTurn[i] = noiseAngle(x, y);
  }

  for (uint16_t i = 0; i < ARRAY_SIZE(noiseSines); i++) noiseSines[i] = (sin16(i << 8) + 16) >> 5;
}

void resetNoise() {
  memset(&noiseState, 0, sizeof(noiseState));
}

// --- noise ---

// each slope direction turns at its own speed, one way or the other
void turnNoiseSlopes() {
  uint32_t t = tickMillis();
  for (uint8_t i = 0; i < NOISE_SLOPES; i++) {
    uint8_t speed = 5 + (i * 7 & 7);
    uint8_t turn = t * speed >> 8;
    uint8_t angle = i * 157 + (i & 1 ? turn : -turn);
    noiseSlopeX[i] = noiseCosine(angle << 8) * 127 >> 10;
    noiseSlopeY[i] = noiseSine(angle << 8) * 127 >> 10;
  }
}

// 0-255, about 128. The top 8 bits of x and y are the grid cell, and the pattern repeats after `across` cells in x.
inline uint8_t noiseAt(uint16_t x, uint16_t y, uint8_t across) {
  uint8_t cellX = x >> 8, cellY = y >> 8, nextX = cellX + 1;
  if (across && nextX >= across) nextX = 0;
  int32_t fx = x & 0xFF, fy = y & 0xFF;

  #define NOISE_SLOPE(cx, cy) (((uint8_t)(cx) * 0x9E35u + (uint8_t)(cy) * 0x6A4Du) >> 9) % NOISE_SLOPES
  uint8_t a = NOISE_SLOPE(cellX, cellY), b = NOISE_SLOPE(nextX, cellY);
  uint8_t c = NOISE_SLOPE(cellX, cellY + 1), d = NOISE_SLOPE(nextX, cellY + 1);

  int32_t atA = noiseSlopeX[a] * fx + noiseSlopeY[a] * fy;
  int32_t atB = noiseSlopeX[b] * (fx - 256) + noiseSlopeY[b] * fy;
  int32_t atC = noiseSlopeX[c] * fx + noiseSlopeY[c] * (fy - 256);
  int32_t atD = noiseSlopeX[d] * (fx - 256) + noiseSlopeY[d] * (fy - 256);

  int32_t easeX = fx * fx * (768 - 2 * fx) >> 16, easeY = fy * fy * (768 - 2 * fy) >> 16;
  int32_t top = atA + ((atB - atA) * easeX >> 8), bottom = atC + ((atD - atC) * easeX >> 8);
  int32_t value = 128 + ((top + ((bottom - top) * easeY >> 8)) * 3 >> 9);
  return value < 0 ? 0 : value > 255 ? 255 : value;
}

// --- touches ---

void touchNoise() {
  NoiseState& s = noiseState;

  for (uint8_t i = 0; i < rippleCount; i++) {
    if (s.rippleRadius[i] == 0) continue;
    s.rippleRadius[i] += rippleGrowth;
    if (s.rippleRadius[i] >= rippleReach) s.rippleRadius[i] = 0;
  }

  for (uint8_t pad = 0; pad < touchPointCount; pad++) {
    if (padPressed(pad)) {
      uint8_t ripple = 0;  // one that's not in use, or else the largest
      for (uint8_t i = 0; i < rippleCount; i++) {
        if (s.rippleRadius[i] == 0) { ripple = i; break; }
        if (s.rippleRadius[i] > s.rippleRadius[ripple]) ripple = i;
      }
      s.rippleRadius[ripple] = 1;
      s.ripplePad[ripple] = pad;
    }

    s.heldTicks[pad] = padTouched(pad) ? qadd8(s.heldTicks[pad], 1) : 0;
    int16_t& swirl = s.swirl[pad];
    int16_t& speed = s.swirlSpeed[pad];

    if (s.heldTicks[pad] > swirlStartTicks) {
      swirl += (swirlMost - swirl + 89) / 90;
      speed = 0;
    } else if (swirl != 0 || speed != 0) {
      // a spring, with some friction
      speed -= swirl / 96 + speed / 17;
      swirl += speed;
      if (abs(swirl) < 48 && abs(speed) < 8) swirl = speed = 0;
    }
  }
}

// --- drawing ---

// the current palette, with its dim colors up to 3 times brighter: many palettes have large dark parts
void noiseBrightPalette(CRGBPalette16& palette) {
  palette = gCurrentPalette;
  for (uint8_t i = 0; i < 16; i++) {
    CRGB& color = palette.entries[i];
    uint16_t brightest = max(color.r, max(color.g, color.b));
    if (brightest == 0) continue;
    uint16_t scale = min((brightest + (255 - brightest) * 5 / 8) * 256 / brightest, 3 * 256);
    for (uint8_t c = 0; c < 3; c++) color[c] = color[c] * scale >> 8;
  }
}

// like ColorFromPalette(), which takes several times longer
inline CRGB noiseColor(const CRGBPalette16& palette, uint8_t index, uint8_t light) {
  const CRGB& a = palette.entries[index >> 4];
  const CRGB& b = palette.entries[((index >> 4) + 1) & 15];
  uint32_t toB = (index & 15) * (light + 1), toA = 16 * (light + 1) - toB;
  return CRGB((a.r * toA + b.r * toB) >> 12, (a.g * toA + b.g * toB) >> 12, (a.b * toA + b.b * toB) >> 12);
}

enum NoiseLook : uint8_t { NOISE_DRIFTING, NOISE_POLAR };

void drawNoise(NoiseLook look) {
  touchNoise();
  turnNoiseSlopes();

  // the swirls and the ripples
  struct Swirl { int16_t x, y, turn; } swirls[touchPointCount];
  struct Ripple { int16_t x, y; int32_t inner; uint32_t width; int16_t radius, strength; } ripples[rippleCount];
  uint8_t swirlCount = 0, movingRipples = 0;

  for (uint8_t i = 0; i < touchPointCount; i++) {
    if (noiseState.swirl[i] == 0) continue;
    // neighboring pads turn opposite ways
    swirls[swirlCount++] = { noiseMap(touchPads[i].x), noiseMap(touchPads[i].y),
                             (int16_t)(i & 1 ? noiseState.swirl[i] : -noiseState.swirl[i]) };
  }
  for (uint8_t i = 0; i < rippleCount; i++) {
    int32_t radius = noiseState.rippleRadius[i];
    if (radius == 0) continue;
    uint8_t pad = noiseState.ripplePad[i];
    int32_t inner = max(radius - rippleWidth, (int32_t)0);
    ripples[movingRipples++] = { noiseMap(touchPads[pad].x), noiseMap(touchPads[pad].y), inner * inner,
                                 (uint32_t)(radius * radius - inner * inner), (int16_t)radius,
                                 (int16_t)(256 - radius * 256 / rippleReach) };
  }

  const uint32_t t = tickMillis();
  const uint16_t scale = 65536 / NOISE_CELL;  // to noise coordinates (256 for each cell), times 256
  const uint8_t colorDrift = t >> 7;
  CRGBPalette16 palette;
  noiseBrightPalette(palette);

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    const int32_t x = noiseMap(coordsX[i]), y = noiseMap(coordsY[i]);
    int32_t movedX = x, movedY = y;
    uint8_t colorShift = 0, glow = 0;

    for (const Swirl* swirl = swirls; swirl < swirls + swirlCount; swirl++) {
      int32_t dx = x - swirl->x, dy = y - swirl->y;
      uint32_t distance2 = dx * dx + dy * dy;
      const uint32_t reach2 = (uint32_t)swirlReach * swirlReach;
      if (distance2 >= reach2) continue;
      uint32_t near = (reach2 - distance2) * 41 >> 14;  // 256 at the pad, 0 at its reach
      near = near * near >> 8;
      int32_t turn = (int32_t)near * swirl->turn >> 2;
      int32_t c = noiseCosine(turn), s = noiseSine(turn);
      movedX += ((dx * c - dy * s) >> 10) - dx;
      movedY += ((dx * s + dy * c) >> 10) - dy;
      glow = qadd8(glow, (near * abs(swirl->turn)) >> 12);
    }

    for (const Ripple* ripple = ripples; ripple < ripples + movingRipples; ripple++) {
      int32_t dx = x - ripple->x, dy = y - ripple->y;
      uint32_t distance2 = dx * dx + dy * dy;
      // inside the inner edge wraps around to a large number, so one comparison checks both edges
      if (distance2 - ripple->inner >= ripple->width) continue;
      int32_t behind = ripple->radius - sqrt16(min(distance2 >> 6, (uint32_t)65535)) * 8;
      if (behind < 0 || behind >= rippleWidth) continue;
      uint32_t wave = (uint32_t)sin8(behind * 256 / rippleWidth - 64) * ripple->strength;  // 0 at both edges
      colorShift += wave >> 9;
      glow = qadd8(glow, wave >> 10);
    }

    uint16_t noiseX, noiseY;
    uint8_t across = 0;
    if (look == NOISE_DRIFTING) {
      noiseX = ((movedX * scale) >> 8) + t / 24;
      noiseY = ((movedY * scale) >> 8) - t / 31;
    } else {
      uint16_t angle = noiseTurn[i], radius = noiseRadius[i];
      if (movedX != x || movedY != y) {
        int32_t dx = movedX - noiseMiddleX, dy = movedY - noiseMiddleY;
        angle = noiseAngle(dx, dy);
        radius = sqrt16(min((uint32_t)(dx * dx + dy * dy) >> 4, (uint32_t)65535)) * 4;
      }
      across = 6;  // cells around the middle
      noiseX = angle * across >> 8;
      noiseY = (radius * scale >> 8) - t / 9;
    }

    uint8_t color = noiseAt(noiseX, noiseY, across);
    uint8_t light = noiseAt(noiseX + (across ? 0 : 0x5300), noiseY + 0x3580, across);
    uint8_t index = scale8(triwave8(color + colorDrift + colorShift), 240);
    light = qadd8(70, scale8(qadd8(light, light >> 1), 185));
    leds[i] = noiseColor(palette, index, qadd8(light, glow));
  }
}

void driftingNoise() { drawNoise(NOISE_DRIFTING); }
void polarNoise() { drawNoise(NOISE_POLAR); }
