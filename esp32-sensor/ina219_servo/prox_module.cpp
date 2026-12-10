#include "prox_module.h"
#include "config.h"

static bool stable = false;        // debounced "object present"
static bool candidate = false;
static unsigned long candidateSince = 0;
static bool changedFlag = false;

static bool readPresent() {
  bool level = digitalRead(PROX_PIN);
  return PROX_ACTIVE_LOW ? !level : level;
}

void proxBegin() {
  pinMode(PROX_PIN, INPUT_PULLUP);   // harmless if the module drives OUT push-pull
  stable = candidate = readPresent();
  candidateSince = millis();
}

bool proxRawLevel() { return digitalRead(PROX_PIN); }

bool proxDetected() {
  bool now = readPresent();
  if (now != candidate) {            // input moved: restart the debounce timer
    candidate = now;
    candidateSince = millis();
  } else if (candidate != stable && millis() - candidateSince >= PROX_DEBOUNCE_MS) {
    stable = candidate;
    changedFlag = true;
  }
  return stable;
}

bool proxChanged() {
  proxDetected();                    // refresh state
  bool c = changedFlag;
  changedFlag = false;
  return c;
}
