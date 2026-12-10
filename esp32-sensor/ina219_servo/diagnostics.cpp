#include "diagnostics.h"
#include "config.h"
#include "ina_module.h"
#include "servo_module.h"
#include "net_module.h"
#include "prox_module.h"
#include <WiFi.h>
#include <Wire.h>

static unsigned long lastTick = 0;

// Reads one line from Serial (non-blocking). Returns true when a full line is ready.
static bool readLine(char *buf, size_t len) {
  static size_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') { buf[n] = '\0'; n = 0; return true; }
    if (n < len - 1) buf[n++] = c;
  }
  return false;
}

// ── MODE 1 · I2C scan ──────────────────────────────────────
static void setupScan() {
  Serial.println("\n[TEST 1] I2C scan on SDA=GPIO" + String(I2C_SDA) + " SCL=GPIO" + String(I2C_SCL));
  Serial.println("Expected: one device at 0x40 (INA219).");
}
static void loopScan() {
  if (millis() - lastTick < 2000) return;
  lastTick = millis();
  Serial.println("scanning...");
  i2cScan();
}

// ── MODE 2 · INA219 only ───────────────────────────────────
static float minI = 1e9, maxI = -1e9;
static void setupIna() {
  Serial.println("\n[TEST 2] INA219 only (servo not driven, no network)");
  Serial.println(inaBegin() ? "INA219 found" : "INA219 NOT found — run TEST_MODE 1 first");
  Serial.println("Columns: bus V (at VIN-) | shunt mV | current mA | power mW | min/max mA");
}
static void loopIna() {
  if (millis() - lastTick < 500) return;
  lastTick = millis();
  InaRaw r;
  if (!inaReadRaw(r)) {
    Serial.println("INA219 not ready — retrying");
    inaRetry();
    return;
  }
  minI = min(minI, r.currentmA);
  maxI = max(maxI, r.currentmA);
  Serial.printf("%.2f V | %.2f mV | %.1f mA | %.1f mW | %.1f / %.1f\n", r.busV, r.shuntmV, r.currentmA, r.powermW, minI, maxI);
  if (r.busV < 0.5) Serial.println("  hint: ~0 V -> VIN+ is not connected to the external 5 V supply");
}

// ── MODE 3 · Servo only ────────────────────────────────────
static void servoHelp() {
  Serial.println("Type in the Serial Monitor (line ending: Newline):");
  Serial.println("  0..180 | open | close | sweep");
}
static void servoMoveAndReport(int a) {
  servoMove(a);
  Serial.printf("servo -> %d deg\n", a);
  if (inaReady()) {            // optional: current draw while it moves (only if the INA219 is wired)
    delay(250);
    InaRaw r;
    if (inaReadRaw(r)) Serial.printf("  INA219: %.2f V, %.1f mA\n", r.busV, r.currentmA);
  }
}
static void setupServo() {
  Serial.println("\n[TEST 3] Servo only (no network). Power the SG90 from the external 5 V, common GND.");
  servoBegin();
  inaBegin();                  // not required; just to show current if present
  servoHelp();
}
static void loopServo() {
  char line[32];
  if (!readLine(line, sizeof(line))) return;
  if (strcmp(line, "sweep") == 0) {
    for (int a = 0; a <= 180; a += 10) { servoMoveAndReport(a); delay(300); }
    for (int a = 180; a >= 0; a -= 10) { servoMoveAndReport(a); delay(300); }
    return;
  }
  int a = servoParseCommand(line);
  if (a < 0) { Serial.println("invalid command"); servoHelp(); return; }
  servoMoveAndReport(a);
}

// ── MODE 4 · WiFi only ─────────────────────────────────────
static void setupWifi() {
  Serial.println("\n[TEST 4] WiFi only");
  wifiScan();
  if (wifiConnect(WIFI_TIMEOUT)) {
    Serial.printf("gateway %s, broker configured: %s:%d\n", WiFi.gatewayIP().toString().c_str(), brokerHost(), MQTT_PORT);
  }
}
static void loopWifi() {
  if (millis() - lastTick < 5000) return;
  lastTick = millis();
  if (!wifiEnsure()) return;
  Serial.printf("RSSI %d dBm | TCP %s:%d -> %s\n", WiFi.RSSI(), brokerHost(), MQTT_PORT,
                brokerTcpProbe() ? "OPEN (broker reachable)" : "CLOSED (wrong IP, firewall or Docker down)");
}

// ── MODE 5 · MQTT only ─────────────────────────────────────
static void onTestCommand(const char *msg) {
  Serial.printf("RECEIVED on " TOPIC_COMMANDE ": \"%s\"  (servo NOT moved in this test)\n", msg);
}
static void setupMqtt() {
  Serial.println("\n[TEST 5] MQTT only (servo and INA219 not used)");
  wifiConnect(WIFI_TIMEOUT);
  mqttSetup(onTestCommand);
}
static void loopMqtt() {
  if (!wifiEnsure()) return;
  if (!mqttEnsure()) return;
  mqttLoop();
  if (millis() - lastTick < 3000) return;
  lastTick = millis();
  char msg[48];
  snprintf(msg, sizeof(msg), "{\"hello\":\"esp32\",\"uptime_s\":%lu}", millis() / 1000);
  mqttPublish(TOPIC_TEST, msg);
}


// ── MODE 6 · I2C pin finder ────────────────────────────────
// 1) reads the idle level of the configured pins (a powered breakout pulls SDA/SCL high)
// 2) tries every usable GPIO pair as SDA/SCL and reports where something answers 0x40..0x4F
static void setupPinFinder() {
  Serial.println("\n[TEST 6] I2C pin finder");
  Serial.printf("Idle levels with no pull-up from the ESP32: GPIO%d=%d  GPIO%d=%d\n", I2C_SDA, 0, I2C_SCL, 0);
}
static void runPinFinder() {
  pinMode(I2C_SDA, INPUT_PULLUP); pinMode(I2C_SCL, INPUT_PULLUP); delay(20);
  Serial.printf("With the ESP32 internal pull-up ON: SDA GPIO%d=%d, SCL GPIO%d=%d  (0 = line is shorted to GND or held low by the module)\n",
                I2C_SDA, digitalRead(I2C_SDA), I2C_SCL, digitalRead(I2C_SCL));
  const int pins[] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,21,38,39,40,41,42,47,48};
  const int n = sizeof(pins) / sizeof(pins[0]);
  Serial.println("\n--- levels (INPUT, no pull-up): HIGH means the line is pulled up by something powered");
  for (int i = 0; i < n; i++) {
    pinMode(pins[i], INPUT);
    delay(2);
    Serial.printf("GPIO%-2d=%d  ", pins[i], digitalRead(pins[i]));
    if (i % 6 == 5) Serial.println();
  }
  Serial.println("\n--- trying every SDA/SCL pair (this takes ~30 s)");
  int hits = 0;
  for (int a = 0; a < n; a++) {
    for (int b = 0; b < n; b++) {
      if (a == b) continue;
      Wire.end();
      if (!Wire.begin(pins[a], pins[b], 100000)) continue;
      Wire.setTimeOut(5);
      for (uint8_t addr = 0x40; addr <= 0x4F; addr++) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
          Serial.printf("FOUND device 0x%02X with SDA=GPIO%d SCL=GPIO%d\n", addr, pins[a], pins[b]);
          hits++;
        }
      }
    }
  }
  Wire.end();
  Serial.printf("--- done: %d hit(s)\n", hits);
  if (hits == 0) Serial.println("Nothing answers on ANY pin pair: the INA219 is not powered, GND missing, a wire is broken, or the module is faulty.");
}

// ── MODE 7 · Proximity sensor only ─────────────────────────
static bool lastRaw = false;
static void setupProx() {
  Serial.println("\n[TEST 7] IR proximity sensor only (GPIO" + String(PROX_PIN) + ")");
  Serial.println("Wire: VCC->3.3V, GND->GND, OUT->GPIO" + String(PROX_PIN) + ". Leave EN unconnected first.");
  Serial.println("Move your hand in front of the black/white parts: the level should change.");
  proxBegin();
  lastRaw = proxRawLevel();
}
static void loopProx() {
  if (proxChanged()) Serial.println(proxDetected() ? ">>> DETECTED" : "<<< clear");
  bool raw = proxRawLevel();
  if (raw != lastRaw) { lastRaw = raw; Serial.printf("raw OUT level -> %s\n", raw ? "HIGH" : "LOW"); }
  if (millis() - lastTick < 1000) return;
  lastTick = millis();
  Serial.printf("raw OUT=%s | state=%s  (if it never changes: try EN to VCC, then EN to GND; adjust the pot)\n",
                proxRawLevel() ? "HIGH" : "LOW", proxDetected() ? "DETECTED" : "clear");
}

// ── Dispatch ───────────────────────────────────────────────
void diagSetup() {
#if TEST_MODE == 1
  setupScan();
#elif TEST_MODE == 2
  setupIna();
#elif TEST_MODE == 3
  setupServo();
#elif TEST_MODE == 4
  setupWifi();
#elif TEST_MODE == 5
  setupMqtt();
#elif TEST_MODE == 7
  setupProx();
#elif TEST_MODE == 6
  setupPinFinder();
  runPinFinder();
#endif
}

void diagLoop() {
#if TEST_MODE == 1
  loopScan();
#elif TEST_MODE == 2
  loopIna();
#elif TEST_MODE == 3
  loopServo();
#elif TEST_MODE == 4
  loopWifi();
#elif TEST_MODE == 5
  loopMqtt();
#elif TEST_MODE == 7
  loopProx();
#elif TEST_MODE == 6
  // runs once
#endif
}
