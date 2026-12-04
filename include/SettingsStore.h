#pragma once
#include "SoftClock.h"
#include "Types.h"

// Setpoints, persisted in EEPROM. Hour/minute are routed to the clock.
class SettingsStore {
 public:
  explicit SettingsStore(SoftClock& clock) : clock_(clock) {}
  void begin();  // load from EEPROM or fall back to defaults
  int16_t get(SettingId id) const;
  void set(SettingId id, int16_t value);  // clamps, saves, updates clock
  // Valid range for an item, including cross-limits (T min < T max)
  void limits(SettingId id, int16_t& lo, int16_t& hi) const;

 private:
  void save() const;
  SoftClock& clock_;
  int16_t v_[S_PERSIST_COUNT];
};
