#pragma once
#include "Types.h"

// Drives the outputs: fans, LED strip, humidifier, pump relay, heaters.
class Actuators {
 public:
  void begin();
  void set(Act a, bool on);
  bool isOn(Act a) const { return state_[a]; }
  // Heater power used while ACT_HEAT is on (both dimmers)
  void setHeaterPower(uint8_t percent);
  uint8_t heaterPower() const { return heaterPower_; }
  void allOff();

 private:
  void applyHeat();
  bool state_[ACT_COUNT] = {};
  uint8_t heaterPower_ = 100;
};
