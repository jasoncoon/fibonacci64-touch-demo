// Patterns ported from Pixelblaze (https://electromage.com/pixelblaze), by way of the CycloHex touch demo. Pixelblaze's
// patterns are small programs that work out each LED's color from its position and the time. Pixelblaze's numbers are
// 16.16 fixed point, and so are these (pbNum: 65536 is 1.0), with Pixelblaze's functions below, so they look the same
// and run fast without floating point.
//
// Positions: Pixelblaze's x and y go from 0 to 1 across the map, with y downward. The maps' y goes upward (the fire
// burns upward on the Flower HDR this way), so pbY() turns it over.
// Time: Pixelblaze's time(interval) goes from 0 to 1 every 65.536 * interval seconds; here it follows tickMillis().
//
// Ported, with thanks, from patterns by:
//   Perlin fire: Ben Hencke (wizard), 2022
//   Coronal Mass Ejection: ZRanger1, 2022, with changes by Ben Hencke (wizard), 2023

#pragma once

typedef int32_t pbNum;  // 16.16 fixed point: 65536 is 1.0
#define PB(x) ((pbNum)((x) * 65536.0 + ((x) < 0 ? -0.5 : 0.5)))

// a * b, for products up to 128 either way, to 12 fraction bits (much faster than a 64-bit multiply)
inline pbNum pbMul(pbNum a, pbNum b) {
  return (a >> 4) * (b >> 4) >> 8;
}

// time(interval), from 0 up to 1. Called with a constant interval, this works out its speed when compiling.
#define pbTime(interval) pbTimeAt((uint32_t)(65536.0 / (interval) + 0.5))
inline pbNum pbTimeAt(uint32_t perMilli) {
  return (uint32_t)((uint64_t)tickMillis() * perMilli >> 16) & 0xFFFF;
}

// wave(v): (1 + sin(v * 2 pi)) / 2, from 0 to 1, exactly: for values worked out once a frame
// (a series to x^9 on a quarter turn, in 2.30 fixed point: within 0.001%, with no float library)
pbNum pbWaveExact(pbNum v) {
  uint16_t f = v;
  uint32_t q = f & 0x3FFF;                               // place in the quarter turn
  if (f & 0x4000) q = 0x4000 - q;                        // falling quarter: mirror it
  int64_t x = (int64_t)q << 16, x2 = x * x >> 30;        // x from 0 to 1 over the quarter
  int64_t s = 172272;                                    // (pi/2)^9 / 9!
  s = 5026995 - (s * x2 >> 30);                          // (pi/2)^7 / 7!
  s = 85569306 - (s * x2 >> 30);                         // (pi/2)^5 / 5!
  s = 693598668 - (s * x2 >> 30);                        // (pi/2)^3 / 3!
  s = 1686629713 - (s * x2 >> 30);                       // pi/2
  s = s * x >> 30;                                       // sin(x * pi/2), 1.0 = 2^30
  int32_t h = (int32_t)((s + 16384) >> 15);              // as 16.16 over 2
  return f & 0x8000 ? 32768 - h : 32768 + h;
}

inline uint8_t pbByte(pbNum v) {
  return v <= 0 ? 0 : v >= 65535 ? 255 : v >> 8;
}

// hsv(h, s, v): h wraps around, s and v are from 0 to 1
inline CRGB pbHsv(pbNum h, pbNum s, pbNum v) {
  return CHSV(h >> 8, pbByte(s), pbByte(v));
}

// --- positions ---

// map units (0-255) to 0-1
inline pbNum pbX(uint16_t led) {
  return coordsX[led] * 257;
}

inline pbNum pbY(uint16_t led) {
  return (255 - coordsY[led]) * 257;
}

// --- Perlin noise ---

// the Perlin noise is the slowest code here: built for speed (the rest of the program is built for size)
#pragma GCC push_options
#pragma GCC optimize("O2")

// puts the noise function and its tables in RAM (about 1.9 KB), where they run faster: the chip has to wait for its flash
#define PB_IN_RAM(name) __attribute__((section(".data.pb" name)))
// Pixelblaze's perlin functions are stb_perlin's (by Sean Barrett, public domain), with its tables and gradients, so
// these make the same noise: in 16.16, with 12 fraction bits inside a cell.

PB_IN_RAM("Hash") uint8_t pbPerlinHash[256] = {
  23, 125, 161, 52, 103, 117, 70, 37, 247, 101, 203, 169, 124, 126, 44, 123, 152, 238, 145, 45, 171, 114, 253, 10,
  192, 136, 4, 157, 249, 30, 35, 72, 175, 63, 77, 90, 181, 16, 96, 111, 133, 104, 75, 162, 93, 56, 66, 240,
  8, 50, 84, 229, 49, 210, 173, 239, 141, 1, 87, 18, 2, 198, 143, 57, 225, 160, 58, 217, 168, 206, 245, 204,
  199, 6, 73, 60, 20, 230, 211, 233, 94, 200, 88, 9, 74, 155, 33, 15, 219, 130, 226, 202, 83, 236, 42, 172,
  165, 218, 55, 222, 46, 107, 98, 154, 109, 67, 196, 178, 127, 158, 13, 243, 65, 79, 166, 248, 25, 224, 115, 80,
  68, 51, 184, 128, 232, 208, 151, 122, 26, 212, 105, 43, 179, 213, 235, 148, 146, 89, 14, 195, 28, 78, 112, 76,
  250, 47, 24, 251, 140, 108, 186, 190, 228, 170, 183, 139, 39, 188, 244, 246, 132, 48, 119, 144, 180, 138, 134, 193,
  82, 182, 120, 121, 86, 220, 209, 3, 91, 241, 149, 85, 205, 150, 113, 216, 31, 100, 41, 164, 177, 214, 153, 231,
  38, 71, 185, 174, 97, 201, 29, 95, 7, 92, 54, 254, 191, 118, 34, 221, 131, 11, 163, 99, 234, 81, 227, 147,
  156, 176, 17, 142, 69, 12, 110, 62, 27, 255, 0, 194, 59, 116, 242, 252, 19, 21, 187, 53, 207, 129, 64, 135,
  61, 40, 167, 237, 102, 223, 106, 159, 197, 189, 215, 137, 36, 32, 22, 5,
};

// stb_perlin's gradient for each hash: 0 to 11, the list in pbPerlinGrad()
PB_IN_RAM("Gradient") uint8_t pbPerlinGradient[256] = {
  7, 9, 5, 0, 11, 1, 6, 9, 3, 9, 11, 1, 8, 10, 4, 7, 8, 6, 1, 5, 3, 10, 9, 10, 0, 8, 4, 1, 5, 2, 7, 8,
  7, 11, 9, 10, 1, 0, 4, 7, 5, 0, 11, 6, 1, 4, 2, 8, 8, 10, 4, 9, 9, 2, 5, 7, 9, 1, 7, 2, 2, 6, 11, 5,
  5, 4, 6, 9, 0, 1, 1, 0, 7, 6, 9, 8, 4, 10, 3, 1, 2, 8, 8, 9, 10, 11, 5, 11, 11, 2, 6, 10, 3, 4, 2, 4,
  9, 10, 3, 2, 6, 3, 6, 10, 5, 3, 4, 10, 11, 2, 9, 11, 1, 11, 10, 4, 9, 4, 11, 0, 4, 11, 4, 0, 0, 0, 7, 6,
  10, 4, 1, 3, 11, 5, 3, 4, 2, 9, 1, 3, 0, 1, 8, 0, 6, 7, 8, 7, 0, 4, 6, 10, 8, 2, 3, 11, 11, 8, 0, 2,
  4, 8, 3, 0, 0, 10, 6, 1, 2, 2, 4, 5, 6, 0, 1, 3, 11, 9, 5, 5, 9, 6, 9, 8, 3, 8, 1, 8, 9, 6, 9, 11,
  10, 7, 5, 6, 5, 9, 1, 3, 7, 0, 2, 10, 11, 2, 6, 1, 3, 11, 7, 7, 2, 1, 7, 3, 0, 8, 1, 1, 5, 0, 6, 10,
  11, 11, 0, 2, 7, 0, 10, 8, 3, 5, 7, 1, 11, 1, 0, 7, 9, 0, 11, 5, 10, 3, 2, 3, 5, 9, 7, 9, 8, 4, 6, 5,
};

uint8_t pbWrapX;  // setPerlinWrap(x, 256, 256): 0 for 256, the default

// the gradient at a corner, dotted with the way to the point (each gradient is two of x, y and z, either way)
__attribute__((always_inline)) inline int32_t pbPerlinGrad(uint8_t at, int32_t x, int32_t y, int32_t z) {
  switch (pbPerlinGradient[at]) {
    case 0: return x + y;
    case 1: return y - x;
    case 2: return x - y;
    case 3: return -x - y;
    case 4: return x + z;
    case 5: return z - x;
    case 6: return x - z;
    case 7: return -x - z;
    case 8: return y + z;
    case 9: return z - y;
    case 10: return y - z;
    default: return -y - z;
  }
}

// 6t^5 - 15t^4 + 10t^3: from 0 to 1, with no slope or curve at either end, 12 fraction bits
__attribute__((always_inline)) inline int32_t pbPerlinEase(int32_t t) {
  int32_t e = (6 * t - 15 * 4096) * t >> 12;
  e = (e + 10 * 4096) * t >> 12;
  e = e * t >> 12;
  return e * t >> 12;
}

__attribute__((always_inline)) inline int32_t pbPerlinLerp(int32_t a, int32_t b, int32_t t) {
  return a + ((b - a) * t >> 12);
}

// a coordinate times the lacunarity: exact and quick for the usual 2 and 1.5
__attribute__((always_inline)) inline pbNum pbLacunarity(pbNum v, pbNum lacunarity) {
  if (lacunarity == PB(2)) return v * 2;
  if (lacunarity == PB(1.5)) return v + (v >> 1);
  return (int64_t)v * lacunarity >> 16;
}

// z is the same for every LED in a frame, so what depends only on it is worked out once a frame, for each octave
struct PbLayer {
  int32_t fz, gz, w;  // from the near corners, from the far ones, and eased
  uint8_t z0, z1;
};

const uint8_t pbOctaves = 3;
PbLayer pbLayers[pbOctaves];

void pbSetZ(pbNum z, pbNum lacunarity) {
  for (PbLayer& layer : pbLayers) {
    layer.fz = (z >> 4) & 4095;
    layer.gz = layer.fz - 4096;
    layer.w = pbPerlinEase(layer.fz);
    layer.z0 = z >> 16;  // wrapping at 256
    layer.z1 = layer.z0 + 1;
    z = pbLacunarity(z, lacunarity);
  }
}

// perlin(x, y, z, seed): about -1 to 1, with z from pbSetZ()
// (the section's flags are spelled out, and the compiler's own commented out with @, to avoid an assembler warning)
__attribute__((section(".data.pbPerlin,\"aw\",%progbits @"), noinline, long_call))
pbNum pbPerlin(pbNum x, pbNum y, const PbLayer& layer, uint8_t seed) {
  int16_t px = x >> 16, py = y >> 16;
  uint8_t x0, x1, y0 = py, y1 = py + 1, z0 = layer.z0, z1 = layer.z1;  // wrapping at 256
  if (pbWrapX) {
    int16_t wrap = pbWrapX;
    // only a few steps, for x near 0: faster than %, as this chip can't divide
    while (px < 0) px += wrap;
    while (px >= wrap) px -= wrap;
    x0 = px;
    x1 = px + 1 == wrap ? 0 : px + 1;
  } else {
    x0 = px;
    x1 = px + 1;
  }
  int32_t fx = (x >> 4) & 4095, fy = (y >> 4) & 4095, fz = layer.fz;  // from the near corners
  int32_t gx = fx - 4096, gy = fy - 4096, gz = layer.gz;        // from the far ones
  int32_t u = pbPerlinEase(fx), v = pbPerlinEase(fy), w = layer.w;

  uint8_t r0 = pbPerlinHash[(uint8_t)(pbPerlinHash[x0] + seed)];
  uint8_t r1 = pbPerlinHash[(uint8_t)(pbPerlinHash[x1] + seed)];
  uint8_t r00 = pbPerlinHash[(uint8_t)(r0 + y0)], r01 = pbPerlinHash[(uint8_t)(r0 + y1)];
  uint8_t r10 = pbPerlinHash[(uint8_t)(r1 + y0)], r11 = pbPerlinHash[(uint8_t)(r1 + y1)];

  int32_t n00 = pbPerlinLerp(pbPerlinGrad(r00 + z0, fx, fy, fz), pbPerlinGrad(r00 + z1, fx, fy, gz), w);
  int32_t n01 = pbPerlinLerp(pbPerlinGrad(r01 + z0, fx, gy, fz), pbPerlinGrad(r01 + z1, fx, gy, gz), w);
  int32_t n10 = pbPerlinLerp(pbPerlinGrad(r10 + z0, gx, fy, fz), pbPerlinGrad(r10 + z1, gx, fy, gz), w);
  int32_t n11 = pbPerlinLerp(pbPerlinGrad(r11 + z0, gx, gy, fz), pbPerlinGrad(r11 + z1, gx, gy, gz), w);
  return pbPerlinLerp(pbPerlinLerp(n00, n01, v), pbPerlinLerp(n10, n11, v), u) * 16;
}

// perlinRidge(x, y, z, lacunarity, gain, offset, octaves): ridges where the noise crosses 0
// (z, and the same lacunarity, from pbSetZ())
inline pbNum pbPerlinRidge(pbNum x, pbNum y, pbNum lacunarity, pbNum gain, pbNum offset) {
  pbNum sum = 0, amplitude = PB(0.5), previous = PB(1);
  for (uint8_t i = 0; i < pbOctaves; i++) {
    pbNum r = offset - abs(pbPerlin(x, y, pbLayers[i], i));
    r = pbMul(r, r);
    sum += pbMul(pbMul(r, amplitude), previous);
    previous = r;
    x = pbLacunarity(x, lacunarity);
    y = pbLacunarity(y, lacunarity);
    amplitude = pbMul(amplitude, gain);
  }
  return sum;
}

// perlinTurbulence(x, y, z, lacunarity, gain, octaves): the sum of the noise's size at each scale
// (z, and the same lacunarity, from pbSetZ())
inline pbNum pbPerlinTurbulence(pbNum x, pbNum y, pbNum lacunarity, pbNum gain) {
  pbNum sum = 0, amplitude = PB(1);
  for (uint8_t i = 0; i < pbOctaves; i++) {
    sum += abs(pbMul(pbPerlin(x, y, pbLayers[i], i), amplitude));
    x = pbLacunarity(x, lacunarity);
    y = pbLacunarity(y, lacunarity);
    amplitude = pbMul(amplitude, gain);
  }
  return sum;
}

// smoothstep(low, high, v): 0 below low, 1 above high, an S curve between
#define pbSmoothstep(low, high, v) pbSmoothstepBy(v, PB(low), PB(1.0 / ((high) - (low))))
inline pbNum pbSmoothstepBy(pbNum v, pbNum low, pbNum scale) {
  pbNum t = pbMul(v - low, scale);
  if (t <= 0) return 0;
  if (t >= PB(1)) return PB(1);
  return pbMul(pbMul(t, t), PB(3) - 2 * t);
}

// hypot(x, y), for x and y up to about 2 either way
inline pbNum pbHypot(pbNum x, pbNum y) {
  x >>= 4;
  y >>= 4;
  uint32_t n = x * x + y * y, root = 0;  // 24 fraction bits, and under 2^28, so the root starts at bit 26
  for (uint32_t bit = 1ul << 26; bit; bit >>= 2) {
    if (n >= root + bit) {
      n -= root + bit;
      root = (root >> 1) + bit;
    } else {
      root >>= 1;
    }
  }
  return root << 4;
}

// atan2(y, x), in radians (within about 0.001), for x and y up to about 2 either way
inline pbNum pbAtan2(pbNum y, pbNum x) {
  pbNum ax = abs(x), ay = abs(y), big = max(ax, ay);
  if (big == 0) return 0;
  pbNum t = ((uint32_t)min(ax, ay) << 14) / max((uint32_t)big >> 2, (uint32_t)1);  // 0 to 1
  // atan(t) for t from 0 to 1
  pbNum t2 = pbMul(t, t);
  pbNum a = pbMul(t, PB(0.99997726) + pbMul(t2, PB(-0.33262347) + pbMul(t2, PB(0.19354346) +
                pbMul(t2, PB(-0.11643287) + pbMul(t2, PB(0.05265332) + pbMul(t2, PB(-0.01172120)))))));
  if (ay > ax) a = PB(1.570796327) - a;
  if (x < 0) a = PB(3.141592654) - a;
  return y < 0 ? -a : a;
}


inline void pbDraw(uint16_t led, CRGB color) {
  CRGB& out = leds[led];
  out.r = color.r;  // one by one: copying the whole color calls memcpy()
  out.g = color.g;
  out.b = color.b;
}

// --- Perlin Fire ---
// Fire from Perlin noise: a fractal ridge function makes tendrils of flame, rising and changing.

// the fire's palette: black, red at 0.2, yellow at 0.8, white at 1, times the brightness
CRGB pbFirePaint(pbNum v, pbNum brightness) {
  uint8_t at = pbByte(v);
  CRGB color = at < 51 ? CRGB(at * 5, 0, 0) : at < 204 ? CRGB(255, (at - 51) * 5 / 3, 0) : CRGB(255, 255, (at - 204) * 5);
  return color.nscale8(pbByte(brightness));
}

void perlinFire() {
  pbWrapX = 0;
  pbNum morphTime = pbTime(6) * 256, yTime = pbTime(1.3) * 256;
  pbSetZ(morphTime, PB(2));

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    pbNum across = pbX(i) - PB(0.5), y = UPSIDE_DOWN ? PB(1) - 1 - pbY(i) : pbY(i);
    // translate(-0.5, 0), then scale(3, 3)
    pbNum v = pbPerlinRidge(across * 3, y * 3 + yTime, PB(2), PB(0.5), PB(1.1));
    v = pbMul(v, 2 * (PB(1) - pbMul(abs(across), PB(1.8))));  // hotter in the middle
    v = min(pbMul(v, y), PB(1));                               // fading out higher up
    pbDraw(i, pbFirePaint(v, v));
  }
}

// --- Coronal Mass Ejection ---
// A star throwing off flares, from Perlin noise turned into rays around a middle that wanders.
//
// Touch (not in the Pixelblaze original): holding a pad pulls the star toward it, and letting go lets it drift back to
// where it was wandering. With several pads held, it goes toward the middle of them. Each touched pad also glows, so a
// touch shows right away.

const pbNum cmePullMost = PB(0.8);        // how far of the way to the pad the star goes, while it's held
const uint8_t cmePullTicks = 25;          // how quickly it goes there (each tick, 1/10 of the rest of the way: 0.1 s)
const uint8_t cmeReleaseTicks = 48;       // and comes back (0.6 s)
const uint8_t cmeGlowRise = 64;           // each tick while a pad is touched
const uint8_t cmeGlowFade = 240;          // and then scaled by this, of 256, each tick after
const uint16_t cmeGlowReach = 80;         // in map units

struct CmeState {
  pbNum pull;                             // 0 to cmePullMost: how far the star is pulled from where it wanders
  pbNum pullX, pullY;                     // toward this point
  uint8_t glow[touchPointCount];
};

CmeState cmeState;

void resetCme() {
  memset(&cmeState, 0, sizeof(cmeState));
}

// moves the pull with the touches, and the glows
void touchCme() {
  CmeState& s = cmeState;
  int32_t sumX = 0, sumY = 0;
  uint8_t touched = 0;

  for (uint8_t i = 0; i < touchPointCount; i++) {
    if (padTouched(i)) {
      sumX += touchPads[i].x * 257;
      sumY += (255 - touchPads[i].y) * 257;  // the way pbY() goes
      touched++;
      s.glow[i] = qadd8(s.glow[i], cmeGlowRise);
    } else {
      s.glow[i] = scale8(s.glow[i], cmeGlowFade);
    }
  }

  if (touched) {
    pbNum x = sumX / touched, y = sumY / touched;
    if (s.pull < PB(0.05)) {
      // not pulled yet: start from where the pads are
      s.pullX = x;
      s.pullY = y;
    } else {
      // another pad joined in, or let go: move over smoothly
      s.pullX += (x - s.pullX) / 6;
      s.pullY += (y - s.pullY) / 6;
    }
    s.pull += (cmePullMost - s.pull) / cmePullTicks;
  } else {
    s.pull -= s.pull / cmeReleaseTicks + (s.pull > 0);
  }
}

// a soft glow around each touched pad, over the pattern
void drawCmeGlows(uint8_t hue) {
  const uint32_t reach2 = (uint32_t)cmeGlowReach * cmeGlowReach;
  for (uint8_t pad = 0; pad < touchPointCount; pad++) {
    uint8_t glow = cmeState.glow[pad];
    if (glow == 0) continue;
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      int32_t dx = coordsX[i] - touchPads[pad].x, dy = coordsY[i] - touchPads[pad].y;
      uint32_t distance2 = dx * dx + dy * dy;
      if (distance2 >= reach2) continue;
      uint32_t near = (reach2 - distance2) * 256 / reach2;  // 256 at the pad, 0 at its reach
      near = near * near >> 8;
      leds[i] += CHSV(hue, 96, glow * near >> 8);
    }
  }
}

void coronalMassEjection() {
  touchCme();

  pbWrapX = 3;
  const pbNum coreSize = PB(0.2), c2 = coreSize / 4;
  pbNum t1 = pbTime(0.2), noiseTime = pbTime(10) * 256, noiseYTime = pbTime(3) * 256;
  pbSetZ(noiseTime, PB(1.5));

  // where the star is: wandering (sin(...) / 2 + 0.5), and pulled toward touched pads
  pbNum middleX = PB(1) - pbWaveExact(pbTime(0.3)), middleY = PB(1) - pbWaveExact(pbTime(0.4));
  middleX += pbMul(cmeState.pullX - middleX, cmeState.pull);
  middleY += pbMul(cmeState.pullY - middleY, cmeState.pull);

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    pbNum x = pbX(i) - middleX, y = pbY(i) - middleY;
    pbNum r = pbHypot(x, y), a = pbAtan2(y, x);
    pbNum v = PB(1) - pbPerlinTurbulence(a, r - noiseYTime, PB(1.5), PB(0.25));
    v = max(pbSmoothstep(0.6, 1, v), PB(1) - (pbMul(r, v) - c2) * 5);  // (r * v - c2) / coreSize
    v = pbMul(v, v);
    pbDraw(i, pbHsv(t1 - pbMul(PB(0.3125), v), pbMul(PB(6.5), r) - v, v));
  }

  // as the touch waves would fade it, for the other patterns
  fadeToBlackBy(leds, NUM_LEDS, PATTERN_FADE);
  drawCmeGlows(t1 >> 8);
}

#pragma GCC pop_options
