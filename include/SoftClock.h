#pragma once
#include <Arduino.h>

// Time of day kept with millis() (the wiring has no RTC module).
// Set it from the settings carousel ("Ordua" / "Minutuak").
class SoftClock {
 public:
  void update();
  uint8_t hour() const { return minuteOfDay() / 60; }
  uint8_t minute() const { return minuteOfDay() % 60; }
  void setTime(uint8_t h, uint8_t m);

 private:
  uint16_t minuteOfDay() const;
  uint32_t baseMs_ = 0;           // millis() at baseMinute_
  uint16_t baseMinute_ = 12 * 60;
};
