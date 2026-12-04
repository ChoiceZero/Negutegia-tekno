#include "SoftClock.h"

namespace {
constexpr uint32_t MS_PER_MIN = 60000UL;
constexpr uint16_t MIN_PER_DAY = 1440;
}  // namespace

void SoftClock::update() {
  // Re-base once a day so the millis() difference never overflows.
  uint32_t elapsedMin = (millis() - baseMs_) / MS_PER_MIN;
  if (elapsedMin >= MIN_PER_DAY) {
    baseMinute_ = (baseMinute_ + elapsedMin) % MIN_PER_DAY;
    baseMs_ += elapsedMin * MS_PER_MIN;
  }
}

uint16_t SoftClock::minuteOfDay() const {
  uint32_t elapsedMin = (millis() - baseMs_) / MS_PER_MIN;
  return (baseMinute_ + elapsedMin) % MIN_PER_DAY;
}

void SoftClock::setTime(uint8_t h, uint8_t m) {
  baseMinute_ = (h % 24) * 60 + (m % 60);
  baseMs_ = millis();
}
