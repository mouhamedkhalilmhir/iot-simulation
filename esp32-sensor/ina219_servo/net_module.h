#pragma once
#include <Arduino.h>

// Network module: WiFi + MQTT only. No sensor, no servo.

typedef void (*CommandHandler)(const char *message);   // called for each message on TOPIC_COMMANDE

void        wifiScan();                                // list visible 2.4 GHz networks (SSID, RSSI, channel)
bool        wifiConnect(unsigned long timeoutMs);      // blocking, returns false on timeout
bool        wifiEnsure();                              // true if connected; if dropped, triggers a non-blocking reconnect
const char *brokerHost();
bool        brokerTcpProbe();                          // raw TCP connect to broker:MQTT_PORT (no MQTT)

void        mqttSetup(CommandHandler handler);
bool        mqttEnsure();                              // non-blocking-ish: one attempt every MQTT_RETRY_EVERY ms
bool        mqttConnected();
void        mqttLoop();
bool        mqttPublish(const char *topic, const char *payload, bool retained = false);
const char *mqttStateText();                           // human-readable PubSubClient state
