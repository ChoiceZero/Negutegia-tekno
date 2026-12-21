#pragma once
#include <Arduino.h>

// Debounced input wired to GND (INPUT_PULLUP). "down" = contact closed.
class Button {
 public:
  enum Event : uint8_t {
    NONE = 0,
    PRESS = 1 << 0,    // contact closed
    RELEASE = 1 << 1,  // contact opened
    SHORT = 1 << 2,    // released before the long-press time
    LONG = 1 << 3,     // held for Cfg::LONG_PRESS_MS (fires once)
    REPEAT = 1 << 4,   // auto-repeat while held
  };

  void begin(uint8_t pin);
  uint8_t update(uint32_t now);  // returns a bitmask of Event
  bool isDown() const { return stable_; }

  // 0: settle filter (hardware RC debounce, Cfg::DEBOUNCE_MS). Otherwise software lockout
  // debounce: take the first edge at once, then ignore the pin for this many ms.
  static uint16_t lockoutMs;

 private:
  uint8_t pin_ = 0;
  bool raw_ = false;
  bool stable_ = false;
  bool longFired_ = false;
  uint32_t rawChangedAt_ = 0;
  uint32_t pressedAt_ = 0;
  uint32_t lastRepeatAt_ = 0;
};
