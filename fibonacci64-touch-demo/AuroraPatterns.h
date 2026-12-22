// Patterns from Aurora (https://github.com/pixelmatix/aurora), by way of the Fibonacci128 touch demo, with thanks to
// @AnjinMeili.
// Copyright (c) 2014 Jason Coon. Cube: also Noel Bundy and Windell H Oskay. Pendulum wave: also Lunarch Studios (CC0 1.0).

#pragma once

// like beatsin8(), a quarter of a turn ahead
uint8_t beatcos8(accum88 bpm, uint8_t low, uint8_t high) {
  return low + scale8(cos8(beat8(bpm)), high - low);
}

// --- cube ---

#pragma GCC push_options
#pragma GCC optimize("O2")

// a wireframe cube, turning. Each LED takes its brightness from the nearest edge, and the edges behind are dimmer.
void cube() {
  static float angleX = 20, angleY = 10;
  static uint8_t cubeHue = 0, cubeStep = 0;

  const float halfWidth = 80, focalLength = 100;
  float distance = beatsin8(2, 160, 200);

  angleX += beatsin8(3, 1, 5) / 100.0f;
  angleY += beatsin8(5, 1, 5, 0, 64) / 100.0f;
  if (angleX >= (float)TWO_PI) angleX -= (float)TWO_PI;
  if (angleY >= (float)TWO_PI) angleY -= (float)TWO_PI;

  float cosX = cosf(angleX), sinX = sinf(angleX), cosY = cosf(angleY), sinY = sinf(angleY);

  // where the corners are on the map
  static const int8_t corners[8][3] = {
    { -1, 1, 1 }, { 1, 1, 1 }, { 1, -1, 1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, 1, -1 }, { 1, -1, -1 }, { -1, -1, -1 },
  };
  int16_t cornerX[8], cornerY[8];
  for (uint8_t i = 0; i < 8; i++) {
    float x = corners[i][0] * halfWidth, y = corners[i][1] * halfWidth, z = corners[i][2] * halfWidth;
    float turned = sinY * x + cosY * z;
    float scale = focalLength / (cosX * turned - sinX * y + distance);
    cornerX[i] = 127.5f + (cosY * x - sinY * z) * scale;
    cornerY[i] = 127.5f - (sinX * turned + cosX * y) * scale;
  }

  static const uint8_t edgeCorners[12][2] = {
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 },
  };
  // each face's corners, in order around it, and its edges (one bit each)
  static const uint8_t faceCorners[6][3] = { { 1, 0, 3 }, { 0, 4, 7 }, { 4, 0, 1 }, { 4, 5, 6 }, { 1, 2, 6 }, { 2, 3, 7 } };
  static const uint16_t faceEdges[6] = { 0x00F, 0x988, 0x311, 0x0F0, 0x622, 0xC44 };

  uint16_t edgesInFront = 0;
  for (uint8_t face = 0; face < 6; face++) {
    const uint8_t* c = faceCorners[face];
    int32_t cross = (int32_t)(cornerX[c[1]] - cornerX[c[0]]) * (cornerY[c[2]] - cornerY[c[0]]) -
                    (int32_t)(cornerY[c[1]] - cornerY[c[0]]) * (cornerX[c[2]] - cornerX[c[0]]);
    if (cross >= 0) edgesInFront |= faceEdges[face];
  }

  // the divisions are done here, once for each edge, because they're slow on this chip
  struct Edge {
    int32_t x, y, dx, dy;   // from one corner to the other
    int32_t length2;
    int32_t stepX, stepY;   // dx and dy / length2, with 22 fraction bits (they're under 512, so this fits)
  };
  Edge edges[12];
  for (uint8_t i = 0; i < 12; i++) {
    Edge& e = edges[i];
    uint8_t from = edgeCorners[i][0], to = edgeCorners[i][1];
    e.x = cornerX[from];
    e.y = cornerY[from];
    e.dx = cornerX[to] - e.x;
    e.dy = cornerY[to] - e.y;
    e.length2 = max(e.dx * e.dx + e.dy * e.dy, (int32_t)1);
    e.stepX = e.dx * (1l << 22) / e.length2;
    e.stepY = e.dy * (1l << 22) / e.length2;
  }

  fadeToBlackBy(leds, NUM_LEDS, 180);

  const int32_t reach2 = reachSquared(30);
  const uint32_t brightScale = 255ul * 65536 / reach2;
  CRGB color = ColorFromPalette(gCurrentPalette, cubeHue);

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int32_t nearest = reach2;
    bool inFront = false;

    for (uint8_t edge = 0; edge < 12; edge++) {
      const Edge& e = edges[edge];
      int32_t x = coordsX[i] - e.x, y = coordsY[i] - e.y;
      int32_t along = x * e.dx + y * e.dy;  // how far along the edge its nearest point is, 0 to length2
      if (along >= e.length2) {
        x -= e.dx;
        y -= e.dy;
      } else if (along > 0) {
        x -= along * e.stepX / (1l << 22);
        y -= along * e.stepY / (1l << 22);
      }
      int32_t distance2 = x * x + y * y;
      if (distance2 < nearest) {
        nearest = distance2;
        inFront = edgesInFront >> edge & 1;
      }
    }

    if (nearest >= reach2) continue;
    uint8_t bright = (reach2 - nearest) * brightScale >> 16;
    if (!inFront) bright /= 3;
    CRGB lit = color;
    leds[i] += lit.nscale8(bright / 2);
    if (inFront && leds[i].getLuma() < 64) leds[i] += CHSV(0, 0, 64);
  }

  if (++cubeStep >= 8) {
    cubeStep = 0;
    cubeHue += 3;
  }
}

#pragma GCC pop_options

// --- wave ---

// a wave of dots across the board, or two that mirror each other, turning slowly one way and the other
void dotWave() {
  const uint8_t length = 32;
  static uint8_t theta = 0, waveHue = 0;
  static bool started = false, sideways, backward, mirrored;
  // 65536 is a full turn; the angle has 8 more fraction bits
  static uint32_t angle = 0;
  static uint16_t phase, phaseSpeed, topSpeed;

  bool newShape = !started, newSpeeds = !started;
  EVERY_N_SECONDS(10) { newShape = true; }
  EVERY_N_SECONDS(8) { newSpeeds = true; }
  if (!started) phase = random16();
  started = true;

  if (newShape) {
    uint8_t choice = random8();
    sideways = choice & 1;
    backward = choice & 2;
    mirrored = choice & 4;
  }
  if (newSpeeds) {
    phaseSpeed = random16(31, 188);
    topSpeed = random16(156, 521);
  }

  phase += phaseSpeed;
  angle += (int32_t)sin16(phase) * topSpeed >> 7;
  int32_t cosine = cos16(angle >> 8), sine = sin16(angle >> 8);

  fadeToBlackBy(leds, NUM_LEDS, 60);

  Dot dots[length * 2];
  uint8_t count = 0;
  for (uint8_t i = 0; i < length; i++) {
    uint8_t along = i * 8;
    uint8_t across = quadwave8(along * 2 + (backward ? -theta : theta));
    CRGB color = ColorFromPalette(gCurrentPalette, along + waveHue);

    for (uint8_t copy = 0; copy <= mirrored; copy++) {
      int32_t x = along - 128, y = (copy ? 255 - across : across) - 128;
      if (sideways) {
        int32_t swapped = x;
        x = y;
        y = swapped;
      }
      dots[count++] = Dot { (int16_t)(128 + ((x * cosine + y * sine) >> 15)), (int16_t)(128 + ((y * cosine - x * sine) >> 15)), color };
    }
  }
  drawDots(dots, count, 20);

  theta++;
  waveHue++;
}

// --- drifting and swinging dots ---

// rings of one dot each, the inner ones faster
void incrementalDrift() {
  fadeToBlackBy(leds, NUM_LEDS, 255 - beatsin8(2, 210, 230));

  Dot dots[15];
  for (uint8_t i = 0; i < ARRAY_SIZE(dots); i++) {
    uint8_t radius = (i + 2) * 8 - (i == 14);  // the last one, 128, would go past the edge of the map
    uint8_t speed = (15 - i) * 2;
    dots[i] = Dot { beatcos8(speed, 128 - radius, 128 + radius), beatsin8(speed, 128 - radius, 128 + radius),
                    ColorFromPalette(gCurrentPalette, i * 15) };
  }
  drawDots(dots, ARRAY_SIZE(dots), 20);
}

// two groups of circling dots that mirror each other, like a rose
void incrementalDrift2() {
  fadeToBlackBy(leds, NUM_LEDS, 255 - beatsin8(2, 150, 230));

  const uint8_t count = 32;
  Dot dots[count];
  for (uint8_t i = 0; i < count; i++) {
    bool second = i >= count / 2;
    uint8_t step = second ? count - i : i;
    uint8_t low = step * 8, high = min(255, (second ? i + 1 : count - i) * 8);
    uint8_t speed = (second ? step : step + 1) * 2;
    uint8_t sine = beatsin8(speed, low, high), cosine = beatcos8(speed, low, high);
    dots[i] = Dot { second ? sine : cosine, second ? cosine : sine,
                    ColorFromPalette(gCurrentPalette, (second ? step - 1 : step) * 14) };
  }
  drawDots(dots, count, 20);
}

// a row of pendulums, each swinging a little faster than the one before it
void pendulumWave() {
  fadeToBlackBy(leds, NUM_LEDS, 85);

  Dot dots[32];
  for (uint8_t i = 0; i < ARRAY_SIZE(dots); i++) {
    dots[i] = Dot { (int16_t)(i * 8), (int16_t)beatsin16(i + 1, 0, 255), ColorFromPalette(gCurrentPalette, i * 7) };
  }
  drawDots(dots, ARRAY_SIZE(dots), 20);
}
