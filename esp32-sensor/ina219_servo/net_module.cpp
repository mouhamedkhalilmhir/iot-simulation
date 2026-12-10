#include "net_module.h"
#include "config.h"
#include "secrets.h"        // WIFI_SSID, WIFI_PASSWORD, MQTT_SERVER (included ONLY here: it defines variables)
#include <WiFi.h>
#include <PubSubClient.h>

static WiFiClient   espClient;
static PubSubClient mqtt(espClient);
static CommandHandler onCommand = nullptr;
static unsigned long lastMqttAttempt = 0;

const char *brokerHost() { return MQTT_SERVER; }

void wifiScan() {
  WiFi.mode(WIFI_STA);
  Serial.println("WiFi: scanning (the ESP32 only sees 2.4 GHz networks)...");
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++)
    Serial.printf("  %2d. \"%s\"  %d dBm  ch %d\n", i + 1, WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i));
  if (n <= 0) Serial.println("  no network found");
  WiFi.scanDelete();
}

bool wifiConnect(unsigned long timeoutMs) {
  Serial.printf("WiFi: connecting to \"%s\"", WIFI_SSID);
  WiFi.persistent(false);          // don't wear the flash with credentials
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true, true);     // drop any half-open state left from a previous boot
  delay(300);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long start = millis();
  unsigned long lastBegin = start;
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - lastBegin > 7000) {   // association stuck: try again
      lastBegin = millis();
      Serial.print("(retry)");
      WiFi.disconnect();
      delay(200);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    if (millis() - start > timeoutMs) {
      Serial.printf("\nWiFi: FAILED after %lus (status=%d) — wrong SSID/password, 5 GHz-only network, or out of range\n",
                    timeoutMs / 1000, WiFi.status());
      return false;
    }
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nWiFi: connected — IP %s, RSSI %d dBm\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
  return true;
}

// Non-blocking: if the link dropped, ask the stack to reconnect (at most every 5 s) and report "not yet".
bool wifiEnsure() {
  static unsigned long lastTry = 0;
  if (WiFi.status() == WL_CONNECTED) return true;
  if (millis() - lastTry > 5000) {
    lastTry = millis();
    Serial.println("WiFi: link down — reconnecting");
    WiFi.reconnect();
  }
  return false;
}

bool brokerTcpProbe() {
  WiFiClient probe;
  bool ok = probe.connect(MQTT_SERVER, MQTT_PORT, 3000);
  probe.stop();
  return ok;
}

static void rawCallback(char *topic, byte *payload, unsigned int length) {
  if (strcmp(topic, TOPIC_COMMANDE) != 0) return;
  char msg[64];
  unsigned int n = min(length, (unsigned int)(sizeof(msg) - 1));
  memcpy(msg, payload, n);
  msg[n] = '\0';
  if (onCommand) onCommand(msg);
}

void mqttSetup(CommandHandler handler) {
  onCommand = handler;
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(rawCallback);
}

bool mqttConnected() { return mqtt.connected(); }

bool mqttEnsure() {
  if (mqtt.connected()) return true;
  if (millis() - lastMqttAttempt < MQTT_RETRY_EVERY && lastMqttAttempt != 0) return false;
  lastMqttAttempt = millis();

  Serial.printf("MQTT: connecting to %s:%d ... ", MQTT_SERVER, MQTT_PORT);
  if (mqtt.connect(MQTT_CLIENT_ID)) {
    Serial.println("connected");
    mqtt.subscribe(TOPIC_COMMANDE, 1);   // (re)subscribe after every reconnect
    Serial.println("MQTT: subscribed to " TOPIC_COMMANDE);
    return true;
  }
  Serial.printf("failed (%s) — retry in %ds\n", mqttStateText(), MQTT_RETRY_EVERY / 1000);
  return false;
}

void mqttLoop() { mqtt.loop(); }

bool mqttPublish(const char *topic, const char *payload, bool retained) {
  bool ok = mqtt.publish(topic, payload, retained);
  Serial.printf("%s -> %s  %s\n", ok ? "OK  " : "FAIL", topic, payload);
  return ok;
}

const char *mqttStateText() {
  switch (mqtt.state()) {
    case -4: return "rc=-4 timeout waiting for broker";
    case -3: return "rc=-3 connection lost";
    case -2: return "rc=-2 broker unreachable: wrong IP / port 1884 blocked by firewall / Docker down";
    case -1: return "rc=-1 disconnected";
    case 0:  return "rc=0 connected";
    case 1:  return "rc=1 bad protocol";
    case 2:  return "rc=2 client id rejected";
    case 3:  return "rc=3 broker unavailable";
    case 4:  return "rc=4 bad credentials";
    case 5:  return "rc=5 not authorized";
    default: return "unknown";
  }
}
