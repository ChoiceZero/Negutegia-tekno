#include "Actuators.h"
#include "AcDimmer.h"
#include "Config.h"

namespace {
// Digital output pin for each actuator (ACT_HEAT uses the dimmers instead)
constexpr uint8_t NO_PIN = 0xFF;
const uint8_t OUT_PIN[ACT_COUNT] = {
    Pins::FANS,        // ACT_COOL
    NO_PIN,            // ACT_HEAT
    Pins::HUMIDIFIER,  // ACT_HUMIDIFY
    Pins::PUMP_RELAY,  // ACT_IRRIGATE
    Pins::LED_STRIP,   // ACT_LIGHT
};
}  // namespace

void Actuators::begin() {
  for (uint8_t i = 0; i < ACT_COUNT; i++) {
    if (OUT_PIN[i] == NO_PIN) continue;
    digitalWrite(OUT_PIN[i], LOW);
    pinMode(OUT_PIN[i], OUTPUT);
  }
  AcDimmer::begin();
  allOff();
}

void Actuators::set(Act a, bool on) {
  if (a >= ACT_COUNT) return;
  state_[a] = on;
  if (a == ACT_HEAT) {
    applyHeat();
  } else {
    digitalWrite(OUT_PIN[a], on ? HIGH : LOW);
  }
}

void Actuators::setHeaterPower(uint8_t percent) {
  heaterPower_ = percent > 100 ? 100 : percent;
  applyHeat();
}

void Actuators::applyHeat() {
  uint8_t p = state_[ACT_HEAT] ? heaterPower_ : 0;
  AcDimmer::setPower(0, p);
  AcDimmer::setPower(1, p);
}

void Actuators::allOff() {
  for (uint8_t i = 0; i < ACT_COUNT; i++) set(static_cast<Act>(i), false);
}
