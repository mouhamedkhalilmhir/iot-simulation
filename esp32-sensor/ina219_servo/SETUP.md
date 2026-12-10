# ESP32-S3 + INA219 + SG90 Servo Setup

The ESP32 measures the servo's power with an INA219 and drives an SG90 servo
from MQTT commands.

| Direction | Topic | Payload |
|-----------|-------|---------|
| ESP32 → broker | `usine/machine/energie` | `{"voltage":5.02,"current_mA":120.4,"power_mW":604.1,"current_peak_mA":410.0}` (every 2 s) |
| broker → ESP32 | `usine/ligne1/commande` | `open` / `ouvrir`, `close` / `fermer`, `0`..`180`, or `{"angle":90}` |
| ESP32 → broker | `usine/ligne1/servo/etat` | `{"angle":90,"state":"open"}` (retained, after each move) |

`voltage`, `current_mA` and `power_mW` are averages over the 2 s window (sampled every 100 ms);
`current_peak_mA` is the highest current in that window, which catches the servo's start-up spike.

## Prerequisites

Install these in Arduino IDE (**Tools → Manage Libraries**):
- **PubSubClient** by Nick O'Leary
- **Adafruit INA219** by Adafruit (accept its dependency **Adafruit BusIO**)
- **ESP32Servo** by Kevin Harrington / madhephaestus
- **ArduinoJson** by Benoit Blanchon

Or from a terminal with the Arduino CLI that ships with Arduino IDE:

```powershell
& "$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe" lib install "PubSubClient" "Adafruit INA219" "ESP32Servo" "ArduinoJson"
```

Tested versions: PubSubClient 2.8, Adafruit INA219 1.2.3, Adafruit BusIO 1.17.4, ESP32Servo 6.0.0, ArduinoJson 7.4.3,
esp32 core 3.3.11, board **ESP32S3 Dev Module** (`esp32:esp32:esp32s3`). Library warnings about the deprecated
MCPWM driver and enum conversions are harmless.

Board setup is the same as [dht11_publisher/SETUP.md](../dht11_publisher/SETUP.md).

## Wiring

```
INA219                ESP32-S3 / supply
──────                ─────────────────
VCC              →    3.3V (ESP32)
GND              →    GND (common)
SDA              →    GPIO8
SCL              →    GPIO9
VIN+             →    +5V external supply
VIN-             →    SG90 red (+)

SG90 Servo
──────────
red    (+)       →    INA219 VIN-
brown  (GND)     →    GND (common)
orange (signal)  →    GPIO5
```

- **Common ground**: the 5 V supply GND, the INA219 GND, the servo brown wire and the ESP32 GND must all be connected.
- Do not power the servo from the ESP32's 3.3 V pin: an SG90 can pull 500+ mA when it starts moving.
- The DHT11 sketch uses GPIO4; this sketch uses GPIO5 (servo) and GPIO6 (proximity sensor).

## Configuration

Copy `secrets.h.example` to `secrets.h` in this folder and fill in:

```c
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* MQTT_SERVER   = "192.168.1.100";  // your PC's local IP
```

`secrets.h` is ignored by git. Open/close angles (`ANGLE_OPEN` = 90°, `ANGLE_CLOSED` = 0°), pins, topics and timings are in `config.h`.

## Test each part on its own (recommended first upload)

The code is split so one job lives in one file, and `TEST_MODE` in [config.h](config.h) picks what the board runs.
Change the number, upload, open the Serial Monitor at 115200 baud. Do them in this order:

| `TEST_MODE` | Tests | What you should see | If it fails |
|---|---|---|---|
| `1` | I2C bus | `device at 0x40  <- INA219 (expected)` | nothing found → SDA/SCL swapped or loose, INA219 VCC not on 3.3 V, no GND |
| `2` | INA219 | `5.0x V \| .. mV \| .. mA \| .. mW` every 0.5 s | ~0 V → VIN+ not on the external 5 V; V ok but 0 mA → servo not connected on VIN- |
| `3` | Servo | type `90`, `0`, `open`, `close`, `sweep`; the servo moves (and shows mA if the INA219 is wired) | no move → servo powered from 3.3 V, GND not common, signal not on GPIO5 |
| `4` | WiFi | IP + RSSI, then `TCP <broker>:1884 -> OPEN` every 5 s | connect fails → SSID/password, 2.4 GHz network needed; TCP CLOSED → wrong `MQTT_SERVER`, firewall, Docker down |
| `5` | MQTT | publishes `usine/sensor/test` every 3 s, prints commands it receives (servo not moved) | see the `rc=` text printed on failure |
| `6` | I2C pin finder | tries every GPIO pair for the INA219 and prints where it answers | nothing on any pair → INA219 unpowered / not soldered / faulty |
| `7` | IR proximity sensor | `raw OUT=HIGH/LOW`, `>>> DETECTED` when you put a hand in front | never changes → try EN to VCC, then EN to GND; turn the sensitivity pot |
| `0` | everything | normal operation | - |

Mode 5 check from the PC: `mosquitto_sub -h localhost -p 1884 -t "usine/sensor/test"` should show the heartbeat.
To test the receive path, send a command with the `telegraf` account (see below): the ESP32 prints `RECEIVED ...`.

Set `TEST_MODE 0` for the real run. In mode 0 a WiFi or broker outage no longer blocks the sampling loop.

File layout: `ina_module.*` (I2C + INA219), `servo_module.*` (servo + command parsing), `net_module.*` (WiFi + MQTT, the only file that reads `secrets.h`), `diagnostics.*` (the tests).

## Upload & Test (full application, `TEST_MODE 0`)

1. Upload, then open the **Serial Monitor** at 115200 baud. You should see:
   ```
   INA219 found
   WiFi connected — IP: 192.168.1.xxx
   Connecting to MQTT...connected
   Subscribed to usine/ligne1/commande
   OK → usine/ligne1/servo/etat  {"angle":0,"state":"closed"}
   [3s] OK → usine/machine/energie  {"voltage":5.04,"current_mA":6.2,"power_mW":31.0,"current_peak_mA":8.1}
   ```
2. Send a command with the dashboard account (the only one allowed to write the command topic):
   ```powershell
   mosquitto_pub -h localhost -p 1883 -u telegraf -P telegraf_password -t usine/ligne1/commande -m open
   ```
   or use the **Ouvrir / Fermer / slider** buttons in the web dashboard (section "Servo & energie").
3. An anonymous client on port 1884 can read commands but **cannot** send them (ACL).

## Security notes

- The ESP32 connects anonymously on the OT port 1884, like the DHT11 sensor. The ACL lets anonymous
  clients publish `usine/machine/energie` and `usine/ligne1/servo/etat` and read `usine/ligne1/commande`, nothing more.
- Commands are **not retained**: an ESP32 that reboots starts closed and does not replay an old command.
- The SG90 has no position sensor: the published `angle` is the position the ESP32 applied.

## IR proximity sensor + safety interlock

Wiring (module with pins `GND VCC OUT EN`): `VCC` → 3.3 V (so OUT is 3.3 V-safe), `GND` → GND, `OUT` → GPIO6, `EN` left unconnected at first.
It detects presence within a range set by the potentiometer; it does **not** measure a distance in cm.
Most modules pull OUT low when an object is present (`PROX_ACTIVE_LOW 1` in `config.h`; mode 7 shows the real behaviour).

In the full application an object in front of the sensor **closes the servo and refuses `open`/angle commands** (the dashboard
state shows `"interlock":true`). Presence is published on `usine/sensor/presence` as `{"present":true}` (anonymous may write `usine/sensor/#`).

## Generated energy data (when the INA219 is absent)

If the INA219 is not found at boot, the ESP32 generates plausible values (about 5.05 V, about 6 mA idle, a current spike of about 350 mA
when the servo moves) and publishes them on `usine/machine/energie` with `"simulated":true`. Say so during the demo: they are not measurements.
If the real INA219 is wired later, the sketch switches to real readings by itself.
