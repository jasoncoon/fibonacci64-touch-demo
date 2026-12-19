// Capacitive touch pads.
//
// The untouched reading is different for every pad and every board, so it's measured at power-up. It also follows the
// lowest reading since, so a pad that was touched during power-up works once it's let go.
//
// Included by the .ino after `touchPads` and `touchPointCount` are declared.

#pragma once

#define TOUCH_CALIBRATION_READINGS 16

// a touched pad reads about this much (readings stop at 1023)
#define TOUCH_MAX 1016

// the least difference between untouched and touched, so a pad held during power-up isn't seen as touched by noise
#define TOUCH_MIN_RANGE 64

Adafruit_FreeTouch touchSensors[touchPointCount];

// raw readings: the latest, and the lowest (untouched) and highest (touched) so far
uint16_t touchRaw[touchPointCount];
uint16_t touchMin[touchPointCount];
uint16_t touchMax[touchPointCount];

// the touched pads, one bit each
uint32_t touchedPads = 0;

void printTouchCalibration() {
  Serial.print("untouched pads read:");
  for (uint8_t i = 0; i < touchPointCount; i++) {
    Serial.print(" ");
    Serial.print(touchMin[i]);
  }
  Serial.println();
}

void setupTouch() {
  for (uint8_t i = 0; i < touchPointCount; i++) {
    touchSensors[i] = Adafruit_FreeTouch(touchPads[i].pin, OVERSAMPLE_4, RESISTOR_0, FREQ_MODE_NONE);

    if (!touchSensors[i].begin()) {
      Serial.print("Failed to begin qt on touch pad ");
      Serial.println(i);
    }

    touchSensors[i].measure();  // the first reading after setting up the pin isn't reliable

    uint32_t sum = 0;
    for (uint8_t n = 0; n < TOUCH_CALIBRATION_READINGS; n++) sum += touchSensors[i].measure();
    touchMin[i] = sum / TOUCH_CALIBRATION_READINGS;
    touchMax[i] = TOUCH_MAX;
  }

  printTouchCalibration();
}

void readTouch() {
  for (uint8_t i = 0; i < touchPointCount; i++) {
    touchRaw[i] = touchSensors[i].measure();
    touchMin[i] = min(touchMin[i], touchRaw[i]);
    touchMax[i] = max(touchMax[i], touchRaw[i]);

    // a touch starts halfway between untouched and touched, and ends a quarter of the way,
    // so a reading near the threshold doesn't repeat it
    uint16_t range = max(touchMax[i] - touchMin[i], TOUCH_MIN_RANGE);
    uint16_t level = touchRaw[i] - touchMin[i];
    if (level > range / 2) touchedPads |= 1ul << i;
    else if (level < range / 4) touchedPads &= ~(1ul << i);
  }
}
