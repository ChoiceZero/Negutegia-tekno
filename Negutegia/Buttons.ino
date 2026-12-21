#include "Buttons.h"
#include "Config.h"

uint16_t Button::lockoutMs = 0;

void Button::begin(uint8_t pin) {
  pin_ = pin;
  pinMode(pin_, INPUT_PULLUP);
  raw_ = stable_ = digitalRead(pin_) == LOW;
  rawChangedAt_ = millis();
}

uint8_t Button::update(uint32_t now) {
  uint8_t ev = NONE;
  bool r = digitalRead(pin_) == LOW;
  bool changed;
  if (lockoutMs) {
    changed = r != stable_ && now - rawChangedAt_ >= lockoutMs;
    if (changed) rawChangedAt_ = now;  // start the lockout window
  } else {
    if (r != raw_) {
      raw_ = r;
      rawChangedAt_ = now;
    }
    changed = raw_ != stable_ && now - rawChangedAt_ >= Cfg::DEBOUNCE_MS;
  }

  if (changed) {
    stable_ = !stable_;
    if (stable_) {
      ev |= PRESS;
      pressedAt_ = lastRepeatAt_ = now;
      longFired_ = false;
    } else {
      ev |= RELEASE;
      if (!longFired_) ev |= SHORT;
    }
  }

  if (stable_) {
    uint32_t held = now - pressedAt_;
    if (!longFired_ && held >= Cfg::LONG_PRESS_MS) {
      longFired_ = true;
      ev |= LONG;
    }
    if (held >= Cfg::REPEAT_DELAY_MS && now - lastRepeatAt_ >= Cfg::REPEAT_RATE_MS) {
      lastRepeatAt_ = now;
      ev |= REPEAT;
    }
  }
  return ev;
}
