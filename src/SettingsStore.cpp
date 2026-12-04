#include "SettingsStore.h"
#include <EEPROM.h>

namespace {
constexpr uint16_t MAGIC = 0x4E47;  // "NG"
constexpr uint8_t VERSION = 1;
constexpr int EE_ADDR = 0;
constexpr int16_t MIN_TEMP_GAP = 2;  // °C between heating and cooling

struct Blob {
  uint16_t magic;
  uint8_t version;
  int16_t values[S_PERSIST_COUNT];
  uint8_t checksum;
};

uint8_t checksum(const Blob& b) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(&b);
  uint8_t sum = 0;
  for (size_t i = 0; i < offsetof(Blob, checksum); i++) sum = (sum << 1 | sum >> 7) ^ p[i];
  return sum;
}
}  // namespace

void SettingsStore::begin() {
  Blob b;
  EEPROM.get(EE_ADDR, b);
  bool valid = b.magic == MAGIC && b.version == VERSION && b.checksum == checksum(b);
  for (uint8_t i = 0; i < S_PERSIST_COUNT; i++) {
    const SettingMeta& m = SETTING_META[i];
    int16_t x = valid ? b.values[i] : m.def;
    v_[i] = (x < m.min || x > m.max) ? m.def : x;
  }
  if (v_[S_TEMP_MIN] > v_[S_TEMP_MAX] - MIN_TEMP_GAP) {
    v_[S_TEMP_MAX] = SETTING_META[S_TEMP_MAX].def;
    v_[S_TEMP_MIN] = SETTING_META[S_TEMP_MIN].def;
  }
  if (!valid) save();
}

int16_t SettingsStore::get(SettingId id) const {
  if (id < S_PERSIST_COUNT) return v_[id];
  if (id == S_HOUR) return clock_.hour();
  if (id == S_MINUTE) return clock_.minute();
  return 0;
}

void SettingsStore::limits(SettingId id, int16_t& lo, int16_t& hi) const {
  lo = SETTING_META[id].min;
  hi = SETTING_META[id].max;
  if (id == S_TEMP_MAX) lo = max(lo, static_cast<int16_t>(v_[S_TEMP_MIN] + MIN_TEMP_GAP));
  if (id == S_TEMP_MIN) hi = min(hi, static_cast<int16_t>(v_[S_TEMP_MAX] - MIN_TEMP_GAP));
}

void SettingsStore::set(SettingId id, int16_t value) {
  if (id >= S_COUNT) return;
  int16_t lo, hi;
  limits(id, lo, hi);
  value = constrain(value, lo, hi);

  if (id == S_HOUR) {
    clock_.setTime(value, clock_.minute());
  } else if (id == S_MINUTE) {
    clock_.setTime(clock_.hour(), value);
  } else if (v_[id] != value) {
    v_[id] = value;
    save();
  }
}

void SettingsStore::save() const {
  Blob b;
  b.magic = MAGIC;
  b.version = VERSION;
  for (uint8_t i = 0; i < S_PERSIST_COUNT; i++) b.values[i] = v_[i];
  b.checksum = checksum(b);
  EEPROM.put(EE_ADDR, b);  // put() only writes bytes that changed
}
