# ESP32-S3 + DHT11 Sensor Setup

## Prerequisites

Install these in Arduino IDE (**Tools → Manage Libraries**):
- **PubSubClient** by Nick O'Leary
- **DHT sensor library** by Adafruit
- **Adafruit Unified Sensor** (dependency of DHT library)
- **ArduinoJson** by Benoit Blanchon

## Board Setup

1. **File → Preferences → Additional Board Manager URLs:**
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
2. **Tools → Board → Board Manager →** search `esp32` → install **esp32 by Espressif**
3. **Tools → Board →** select **AI Thinker ESP32-S3** (or your specific S3 variant)
4. **Tools → USB Mode →** select **USB-OTG** (or **USB-CDC** depending on your board)
5. **Tools → Port →** select the COM port for your ESP32-S3

## Wiring

```
DHT11 Module          ESP32-S3
────────────          ────────
VCC (+)          →    3.3V
DATA (out)       →    GPIO4
GND (-)          →    GND
```

> Most DHT11 modules have a built-in 10kΩ pull-up resistor.
> If yours has only 3 pins, connect directly. If bare sensor (4 pins), add a 10kΩ resistor between DATA and VCC.

## Configuration

Edit `dht11_publisher.ino` and set:

```c
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* MQTT_SERVER   = "192.168.1.100";  // your PC's local IP
```

Find your PC's IP:
- **Windows:** `ipconfig` → look for IPv4 Address under your WiFi/Ethernet adapter
- **Linux/Mac:** `hostname -I` or `ifconfig`

## Upload & Test

1. Click **Upload** (→ button)
2. Open **Serial Monitor** (Tools → Serial Monitor, 115200 baud)
3. You should see:
   ```
   Connecting to WiFi......connected
   WiFi connected — IP: 192.168.1.xxx
   Connecting to MQTT...connected
   [5s] OK → usine/sensor/dht11  {"temperature":24.5,"humidity":62.3}
   [10s] OK → usine/sensor/dht11  {"temperature":24.6,"humidity":62.1}
   ```

## MQTT Topic

The sensor publishes to: `usine/sensor/dht11`

Payload format:
```json
{
  "temperature": 24.5,
  "humidity": 62.3
}
```
