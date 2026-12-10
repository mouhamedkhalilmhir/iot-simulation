#include "ina_module.h"
#include "config.h"
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <ArduinoJson.h>

static Adafruit_INA219 ina219(INA219_ADDR);
static bool ready = false;
static bool wireStarted = false;
static bool simEnabled = false;
static unsigned long moveStart = 0;   // 0 = servo idle

static float sumV = 0, sumI = 0, sumP = 0, peakI = 0;
static int   count = 0;

static void startWire() {
  if (!wireStarted) {
    Wire.begin(I2C_SDA, I2C_SCL);
    wireStarted = true;
  }
}

void i2cScan() {
  startWire();
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  device at 0x%02X%s\n", addr, addr == INA219_ADDR ? "  <- INA219 (expected)" : "");
      found++;
    }
  }
  if (found == 0) Serial.println("  nothing answered: check SDA/SCL (GPIO8/GPIO9), VCC=3.3V, GND");
}

bool inaBegin() {
  startWire();
  ready = ina219.begin(&Wire);
  return ready;
}

bool inaReady() { return ready; }

bool inaRetry() { return inaBegin(); }

bool inaReadRaw(InaRaw &out) {
  if (!ready) return false;
  out.shuntmV   = ina219.getShuntVoltage_mV();
  out.busV      = ina219.getBusVoltage_V();
  out.currentmA = ina219.getCurrent_mA();
  out.powermW   = ina219.getPower_mW();
  return true;
}

void inaEnableSimulation(bool on) { simEnabled = on; }
bool inaIsSimulated() { return simEnabled && !ready; }
void inaNotifyServoMove() { moveStart = millis(); }

// Plausible SG90 on 5 V: ~6 mA idle, a short ~350 mA start-up spike, ~150 mA while moving (~600 ms).
static void simulateReading(float &v, float &i, float &p) {
  float noise = (random(-100, 101)) / 100.0f;           // -1.0 .. +1.0
  unsigned long dt = moveStart ? millis() - moveStart : 100000UL;
  if (dt < 120)      i = 300 + 80 * (random(0, 101) / 100.0f);
  else if (dt < 700) i = 120 + 60 * (random(0, 101) / 100.0f);
  else if (dt < 1500) i = 15 + 10 * (random(0, 101) / 100.0f);   // holding torque
  else               i = 6 + 1.5f * noise;                        // idle
  v = 5.05f - 0.0006f * i + 0.01f * noise;                       // supply sags under load
  p = v * i;
}

void inaSample() {
  if (!ready) {
    if (!simEnabled) return;
    float v, i, p;
    simulateReading(v, i, p);
    sumV += v; sumI += i; sumP += p;
    if (i > peakI) peakI = i;
    count++;
    return;
  }
  float i = ina219.getCurrent_mA();
  sumV += ina219.getBusVoltage_V();
  sumI += i;
  sumP += ina219.getPower_mW();
  if (i > peakI) peakI = i;
  count++;
}

bool inaBuildPayload(char *buf, size_t len) {
  if (count == 0) return false;
  StaticJsonDocument<192> doc;
  doc["voltage"]         = round(sumV / count * 100.0) / 100.0;
  doc["current_mA"]      = round(sumI / count * 10.0) / 10.0;
  doc["power_mW"]        = round(sumP / count * 10.0) / 10.0;
  doc["current_peak_mA"] = round(peakI * 10.0) / 10.0;
  if (inaIsSimulated()) doc["simulated"] = true;   // never pass generated data off as a measurement
  serializeJson(doc, buf, len);
  sumV = sumI = sumP = peakI = 0;
  count = 0;
  return true;
}
