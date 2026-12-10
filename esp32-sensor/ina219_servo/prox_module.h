#pragma once
#include <Arduino.h>

// Proximity module: digital IR obstacle sensor (OUT pin) only.
// It tells "something is near / not near" (threshold set by the pot on the board), not a distance in cm.

void proxBegin();
bool proxRawLevel();        // raw pin level (HIGH/LOW), for wiring tests
bool proxDetected();        // debounced: true while an object is in front of the sensor
bool proxChanged();         // true once when the debounced state just changed (call every loop)
