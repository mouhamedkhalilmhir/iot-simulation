#pragma once
#include <Arduino.h>

// ════════════════════════════════════════════════════════════
//  TEST_MODE — choose what the board runs (change, then re-upload)
//
//    0 = FULL APPLICATION (INA219 + servo + WiFi + MQTT)
//    1 = I2C scan          → is the INA219 visible on the bus?
//    2 = INA219 only       → live V / mA / mW on the Serial Monitor
//    3 = Servo only        → move it by typing commands in Serial
//    4 = WiFi only         → connect, RSSI, TCP probe of the broker
//    5 = MQTT only         → publish a test message, print commands
//    6 = I2C pin finder    → finds which GPIO pair the INA219 is really on
//    7 = Proximity sensor  → prints OUT level, shows DETECTED / clear
//
//  Modes 1–5 never touch the other parts, so a failure points at
//  exactly one thing (wiring, power, network or broker).
// ════════════════════════════════════════════════════════════
#define TEST_MODE 0

// ── MQTT (Mosquitto — port 1884, OT zone, anonymous + ACL) ──
#define MQTT_PORT          1884
#define MQTT_CLIENT_ID     "esp32-ina219-servo"
#define TOPIC_ENERGIE      "usine/machine/energie"     // publish: INA219 readings
#define TOPIC_COMMANDE     "usine/ligne1/commande"     // subscribe: servo commands
#define TOPIC_SERVO_ETAT   "usine/ligne1/servo/etat"   // publish (retained): servo position
#define TOPIC_TEST         "usine/sensor/test"         // test mode 5 only (anonymous may write usine/sensor/#)

// ── I2C — INA219 ────────────────────────────────────────────
#define I2C_SDA      8      // GPIO8
#define I2C_SCL      9      // GPIO9
#define INA219_ADDR  0x40   // default address (A0/A1 not bridged)

// ── Servo SG90 ──────────────────────────────────────────────
#define SERVO_PIN       5     // GPIO5 (orange wire)
#define SERVO_MIN_US  500     // pulse width at 0°
#define SERVO_MAX_US 2400     // pulse width at 180°
#define ANGLE_CLOSED    0     // "close" / "fermer"
#define ANGLE_OPEN     90     // "open"  / "ouvrir"

// ── IR proximity sensor (OUT pin; module powered from 3.3 V so OUT is 3.3 V safe) ──
#define PROX_PIN            6     // GPIO6
#define PROX_ACTIVE_LOW     1     // most IR obstacle modules pull OUT LOW when an object is detected (test mode 7 tells you)
#define PROX_DEBOUNCE_MS   80
#define TOPIC_PRESENCE     "usine/sensor/presence"   // publish: {"present":true}

// ── Timing (ms) ─────────────────────────────────────────────
#define SAMPLE_INTERVAL     100   // read INA219 every 100 ms
#define PUBLISH_INTERVAL   2000   // publish the average every 2 s
#define WIFI_TIMEOUT      15000   // give up one WiFi attempt after 15 s
#define MQTT_RETRY_EVERY   3000   // wait between MQTT reconnect attempts
