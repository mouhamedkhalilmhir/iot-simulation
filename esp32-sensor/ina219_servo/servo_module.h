#pragma once
#include <Arduino.h>

// Servo module: PWM + command parsing + safety interlock. No WiFi, no MQTT, no sensors.

void servoBegin();                              // attach and go to the closed position
bool servoMove(int angle);                      // clamps to 0..180; false if refused by the interlock
int  servoAngle();                              // last angle applied (SG90 has no feedback)
void servoSetInterlock(bool on);                // on = only the closed position is allowed
bool servoInterlock();
void servoStateJson(char *buf, size_t len);     // {"angle":90,"state":"open","interlock":false}

// Accepted: open|ouvrir, close|fermer, 0..180, {"angle":0..180}. Returns -1 if invalid.
int  servoParseCommand(const char *raw);
