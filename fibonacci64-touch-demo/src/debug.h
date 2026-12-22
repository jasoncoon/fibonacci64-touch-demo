// Prints timing and touch readings every DEBUG_PRINT_MS, and picks a pattern (until power-off) when its number is sent
// over serial: 0-9, then a for 10, b for 11 and so on. Only in builds that define F64_DEBUG, which works with any board:
//   PlatformIO: PLATFORMIO_BUILD_FLAGS="-D F64_DEBUG" pio run -e f64_flower -t upload -t monitor
//   Arduino IDE: uncomment the F64_DEBUG line near the top of fibonacci64-touch-demo.ino.

#pragma once

#define DEBUG_PRINT_MS 3000

struct DebugStats {
  uint32_t ticks, touchMicros, drawMicros, showMicros, longestMicros, lateTicksBefore, startMillis;
};
DebugStats debugStats;

uint16_t debugLowest[touchPointCount], debugHighest[touchPointCount];

void debugTick(uint32_t touchMicros, uint32_t drawMicros, uint32_t showMicros) {
  for (uint8_t i = 0; i < touchPointCount; i++) {
    if (debugStats.ticks == 0 || touchRaw[i] < debugLowest[i]) debugLowest[i] = touchRaw[i];
    if (debugStats.ticks == 0 || touchRaw[i] > debugHighest[i]) debugHighest[i] = touchRaw[i];
  }

  debugStats.ticks++;
  debugStats.touchMicros += touchMicros;
  debugStats.drawMicros += drawMicros;
  debugStats.showMicros += showMicros;
  debugStats.longestMicros = max(debugStats.longestMicros, touchMicros + drawMicros + showMicros);

  bool picked = false;
  while (Serial.available()) {
    int key = Serial.read();
    uint8_t pattern = key >= 'a' ? key - 'a' + 10 : key - '0';
    if (pattern < patternCount) {
      currentPatternIndex = pattern;
      picked = true;
    }
  }

  uint32_t elapsed = millis() - debugStats.startMillis;
  if (!picked && elapsed < DEBUG_PRINT_MS) return;

  if (!picked) {
    Serial.print("pattern "); Serial.print(tick.pattern);
    Serial.print(" ticks/s "); Serial.print(debugStats.ticks * 1000.0f / elapsed);
    Serial.print(" late "); Serial.print(lateTicks - debugStats.lateTicksBefore);
    Serial.print(" us: touch "); Serial.print(debugStats.touchMicros / debugStats.ticks);
    Serial.print(" draw "); Serial.print(debugStats.drawMicros / debugStats.ticks);
    Serial.print(" show "); Serial.print(debugStats.showMicros / debugStats.ticks);
    Serial.print(" longest "); Serial.print(debugStats.longestMicros);
    Serial.print(" raw");
    for (uint8_t i = 0; i < touchPointCount; i++) {
      Serial.print(" "); Serial.print(debugLowest[i]);
      Serial.print("-"); Serial.print(debugHighest[i]);
    }
    Serial.println();
  }

  debugStats = DebugStats();
  debugStats.lateTicksBefore = lateTicks;
  debugStats.startMillis = millis();
}
