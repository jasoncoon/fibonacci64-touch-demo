// Optional push buttons, enabled by the board file:
//   BUTTON_BRIGHTNESS_PIN  cycles through BRIGHTNESS_LEVELS
//   BUTTON_PATTERN_PIN     cycles through the patterns
// Buttons connect the pin to ground when pressed (the internal pull-up is used).
// The pattern and brightness picked with the buttons are remembered across power cycles (see src/settings.h).
// Included by the .ino after `brightness`, `patterns` and `currentPatternIndex` are declared.

#pragma once

struct DebouncedButton {
  uint8_t pin;
  bool stableState;
  bool lastReading;
  uint32_t lastChangeMillis;

  void begin() {
    pinMode(pin, INPUT_PULLUP);
    stableState = lastReading = digitalRead(pin);
    lastChangeMillis = millis();
  }

  // true once for each press, after the reading has been steady for 20 ms
  bool pressed() {
    bool reading = digitalRead(pin);
    uint32_t now = millis();

    if (reading != lastReading) {
      lastReading = reading;
      lastChangeMillis = now;
    }

    if (reading != stableState && now - lastChangeMillis >= 20) {
      stableState = reading;
      return stableState == LOW;
    }

    return false;
  }
};

#ifdef BUTTON_BRIGHTNESS_PIN
const uint8_t brightnessLevels[] = { BRIGHTNESS_LEVELS };
DebouncedButton brightnessButton = { BUTTON_BRIGHTNESS_PIN };

// next level above the current brightness, wrapping from the brightest to the dimmest
// (BRIGHTNESS_LEVELS must be in ascending order; a brightness between levels goes to the next one up)
void cycleBrightness() {
  uint8_t next = brightnessLevels[0];

  for (uint8_t i = 0; i < ARRAY_SIZE(brightnessLevels); i++) {
    if (brightnessLevels[i] > brightness) {
      next = brightnessLevels[i];
      break;
    }
  }

  brightness = next;
  FastLED.setBrightness(brightness);
  settingsChanged();

  Serial.print("brightness: ");
  Serial.println(brightness);
}
#endif

#ifdef BUTTON_PATTERN_PIN
DebouncedButton patternButton = { BUTTON_PATTERN_PIN };

void cyclePattern() {
  currentPatternIndex = (currentPatternIndex + 1) % patternCount;
  settingsChanged();

  Serial.print("pattern: ");
  Serial.println(currentPatternIndex);
}
#endif

void setupButtons() {
#ifdef BUTTON_BRIGHTNESS_PIN
  brightnessButton.begin();
#endif
#ifdef BUTTON_PATTERN_PIN
  patternButton.begin();
#endif
}

void handleButtons() {
#ifdef BUTTON_BRIGHTNESS_PIN
  if (brightnessButton.pressed()) cycleBrightness();
#endif
#ifdef BUTTON_PATTERN_PIN
  if (patternButton.pressed()) cyclePattern();
#endif
}
