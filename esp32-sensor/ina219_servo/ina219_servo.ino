// ESP32-S3 · servo SG90 + IR proximity sensor + energy data (INA219 or generated) · MQTT
//
// Structure (one job per file, so a problem points at one place):
//   config.h          pins, topics, timings, TEST_MODE
//   ina_module.*      I2C + INA219 only (+ generated data when the sensor is absent)
//   servo_module.*    servo + command parsing + safety interlock only
//   prox_module.*     IR proximity sensor only
//   net_module.*      WiFi + MQTT only (the only file that reads secrets.h)
//   diagnostics.*     stand-alone tests, TEST_MODE 1..7
//
// Set TEST_MODE in config.h: 0 = full application, 1..7 = test one part alone.
//
// Behaviour in the full application:
//   - an object in front of the proximity sensor closes the servo and BLOCKS open commands (interlock)
//   - usine/machine/energie carries real INA219 data, or generated data flagged "simulated":true

#include "config.h"
#include "ina_module.h"
#include "servo_module.h"
#include "prox_module.h"
#include "net_module.h"
#include "diagnostics.h"

#if TEST_MODE != 0
// ── Test builds: run exactly one part ─────────────────────
void setup() {
  Serial.begin(115200);
  delay(1500);
  diagSetup();
}
void loop() { diagLoop(); }

#else
// ── Full application ──────────────────────────────────────
static void publishServoState() {
  char payload[128];
  servoStateJson(payload, sizeof(payload));
  // retained: a dashboard that connects later still sees the current position
  mqttPublish(TOPIC_SERVO_ETAT, payload, true);
}

static void publishPresence() {
  char payload[40];
  snprintf(payload, sizeof(payload), "{\"present\":%s}", proxDetected() ? "true" : "false");
  mqttPublish(TOPIC_PRESENCE, payload);
}

static void onCommand(const char *msg) {
  Serial.printf("<- " TOPIC_COMMANDE "  %s\n", msg);
  int angle = servoParseCommand(msg);
  if (angle < 0) {
    Serial.println("Invalid command — ignored");
    return;
  }
  if (!servoMove(angle)) {
    Serial.println("REFUSED by safety interlock: an object is in front of the sensor");
    publishServoState();
    return;
  }
  inaNotifyServoMove();
  publishServoState();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  servoBegin();
  proxBegin();

  if (inaBegin()) {
    Serial.println("INA219 found — real current/voltage");
  } else {
    inaEnableSimulation(true);
    Serial.println("INA219 NOT found — publishing GENERATED energy data (flagged simulated:true)");
  }

  wifiConnect(WIFI_TIMEOUT);
  mqttSetup(onCommand);
}

static unsigned long lastSample = 0, lastPublish = 0;
static bool wasConnected = false;

void loop() {
  // Network problems must not stop sampling or block the servo.
  if (wifiEnsure() && mqttEnsure()) {
    if (!wasConnected) { publishServoState(); publishPresence(); wasConnected = true; }
    mqttLoop();
  } else {
    wasConnected = false;
  }

  // Safety interlock: react immediately, even when the network is down.
  if (proxChanged()) {
    bool present = proxDetected();
    servoSetInterlock(present);
    Serial.println(present ? "PROXIMITY: object detected -> servo closed, interlock ON"
                           : "PROXIMITY: clear -> interlock OFF");
    if (present && servoAngle() != ANGLE_CLOSED) {
      servoMove(ANGLE_CLOSED);
      inaNotifyServoMove();
    }
    if (mqttConnected()) { publishPresence(); publishServoState(); }
  }

  unsigned long now = millis();

  if (now - lastSample >= SAMPLE_INTERVAL) {
    lastSample = now;
    inaSample();
  }

  if (now - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = now;
    if (!inaReady() && !inaIsSimulated()) {
      Serial.println(inaRetry() ? "INA219 found" : "INA219 not found — skipping");
    } else if (mqttConnected()) {
      char payload[192];
      if (inaBuildPayload(payload, sizeof(payload))) mqttPublish(TOPIC_ENERGIE, payload);
      publishPresence();
    }
    if (!inaReady() && inaIsSimulated()) inaRetry();   // pick up the real sensor if it gets wired later
  }
}
#endif
