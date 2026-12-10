#include "servo_module.h"
#include "config.h"
#include <ESP32Servo.h>
#include <ArduinoJson.h>

static Servo servo;
static int angle = ANGLE_CLOSED;
static bool interlock = false;

void servoBegin() {
  ESP32PWM::allocateTimer(0);
  servo.setPeriodHertz(50);  // SG90 = 50 Hz
  servo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  servoMove(ANGLE_CLOSED);
}

bool servoMove(int a) {
  a = constrain(a, 0, 180);
  if (interlock && a != ANGLE_CLOSED) return false;   // safety: only "closed" while an object is present
  angle = a;
  servo.write(angle);
  return true;
}

void servoSetInterlock(bool on) { interlock = on; }
bool servoInterlock() { return interlock; }

int servoAngle() { return angle; }

void servoStateJson(char *buf, size_t len) {
  StaticJsonDocument<128> doc;
  doc["angle"] = angle;
  if (angle == ANGLE_OPEN)        doc["state"] = "open";
  else if (angle == ANGLE_CLOSED) doc["state"] = "closed";
  else                            doc["state"] = "custom";
  doc["interlock"] = interlock;
  serializeJson(doc, buf, len);
}

int servoParseCommand(const char *raw) {
  String cmd = String(raw);
  cmd.trim();
  cmd.toLowerCase();

  if (cmd == "open"  || cmd == "ouvrir") return ANGLE_OPEN;
  if (cmd == "close" || cmd == "fermer") return ANGLE_CLOSED;

  if (cmd.startsWith("{")) {
    StaticJsonDocument<64> doc;
    if (deserializeJson(doc, cmd) == DeserializationError::Ok && doc["angle"].is<int>()) {
      int a = doc["angle"];
      if (a >= 0 && a <= 180) return a;
    }
    return -1;
  }

  // plain number: every char must be a digit
  if (cmd.length() == 0 || cmd.length() > 3) return -1;
  for (unsigned int i = 0; i < cmd.length(); i++) {
    if (!isDigit(cmd[i])) return -1;
  }
  int a = cmd.toInt();
  return (a >= 0 && a <= 180) ? a : -1;
}
