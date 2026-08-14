#include <WiFi.h> 
#include <PubSubClient.h> // mqtt publish subscribe 
#include <DHT.h>
#include <ArduinoJson.h> //build json payloads 

// ── Configuration ──────────────────────────────────────────
// WiFi
const char* WIFI_SSID     = "KM"; 
const char* WIFI_PASSWORD = "1234567812";

// MQTT (Mosquitto — port 1884, OT zone, no auth)
const char* MQTT_SERVER   = "192.168.110.46";  // <--  PC's local IP where mqtt runs 
const int   MQTT_PORT     = 1884; // ot  zone port 
const char* MQTT_TOPIC    = "usine/sensor/dht11"; //topic that we need to subscribl

// DHT11
#define DHTPIN  4          // GPIO4
#define DHTTYPE DHT11

// Timing
const unsigned long PUBLISH_INTERVAL = 5000;  // 5 seconds

// ── Objects ────────────────────────────────────────────────
DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient mqtt(espClient);

// ── WiFi ───────────────────────────────────────────────────
void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi connected — IP: ");
  Serial.println(WiFi.localIP());
}

// ── MQTT ───────────────────────────────────────────────────
void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to MQTT...");
    if (mqtt.connect("esp32-sensor-dht11")) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqtt.state());
      Serial.println(" — retrying in 3s");
      delay(3000);
    }
  }
}

// ── Setup ──────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);

  dht.begin();

  connectWiFi();

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  connectMQTT();
}

// ── Loop ───────────────────────────────────────────────────
unsigned long lastPublish = 0;

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  if (!mqtt.connected()) {
    connectMQTT();
  }
  mqtt.loop();

  unsigned long now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = now;

    float temperature = dht.readTemperature();   // Celsius
    float humidity    = dht.readHumidity();

    // DHT11 can return NaN on bad reads
    if (isnan(temperature) || isnan(humidity)) {
      Serial.println("DHT11 read error — skipping");
      return;
    }

    // Build JSON payload
    StaticJsonDocument<128> doc;
    doc["temperature"] = round(temperature * 10.0) / 10.0;
    doc["humidity"]    = round(humidity * 10.0) / 10.0;

    char payload[128];
    serializeJson(doc, payload, sizeof(payload));

    // Publish
    boolean published = mqtt.publish(MQTT_TOPIC, payload);

    Serial.print("[");
    Serial.print(millis() / 1000);
    Serial.print("s] ");
    Serial.print(published ? "OK " : "FAIL ");
    Serial.print("→ ");
    Serial.print(MQTT_TOPIC);
    Serial.print("  ");
    Serial.println(payload);
  }
}
