#pragma once
#include <Arduino.h>

// INA219 module: I2C + measurements only. No WiFi, no MQTT, no servo.

struct InaRaw {            // one instantaneous reading
  float busV;              // bus voltage (at VIN-, i.e. across the servo)
  float shuntmV;           // voltage across the shunt resistor
  float currentmA;
  float powermW;
};

void i2cScan();                    // prints every address that answers
bool inaBegin();                   // Wire.begin + sensor init
bool inaReady();
bool inaRetry();
void inaEnableSimulation(bool on);  // generate plausible data while the real sensor is absent
bool inaIsSimulated();              // true only if simulation is on AND the real sensor is not ready
void inaNotifyServoMove();          // lets the simulation draw a current spike like a real SG90                   // call periodically if the sensor appeared late
bool inaReadRaw(InaRaw &out);      // false if sensor not ready

// Windowed average (the servo draws short spikes, so sample fast, publish the mean + peak)
void inaSample();
bool inaBuildPayload(char *buf, size_t len);   // JSON for usine/machine/energie; resets the window
