#pragma once
#include <Arduino.h>

// Actuator systems (same order as the systems flow chart)
enum Act : uint8_t {
  ACT_COOL = 0,   // Hoztu      -> fans
  ACT_HEAT,       // Berotu     -> AC dimmers + heaters
  ACT_HUMIDIFY,   // Hezetu     -> humidifier
  ACT_IRRIGATE,   // Ureztatu   -> pump relay
  ACT_LIGHT,      // Argiztatu  -> LED strip
  ACT_COUNT
};

// Title shown in the manual-control carousel
extern const char* const ACT_TITLE[ACT_COUNT];
// Label shown on the home screen while the system is running
extern const char* const ACT_RUNNING[ACT_COUNT];

struct Readings {
  float tempC = NAN;
  float humidity = NAN;
  uint16_t lux = 0;
  bool bmeOk = false;
};

// Editable values in the settings carousel
enum SettingId : uint8_t {
  S_TEMP_MAX = 0,   // °C   -> cool when T >= value
  S_TEMP_MIN,       // °C   -> heat when T <= value
  S_HUM_MIN,        // %    -> humidify when RH <= value
  S_LUX_MIN,        // lx   -> light when lux <= value
  S_IRRIG_EVERY,    // h    -> irrigation interval (0 = off)
  S_IRRIG_DUR,      // s    -> irrigation duration
  S_PERSIST_COUNT,  // ---- values above are stored in EEPROM
  S_HOUR = S_PERSIST_COUNT,
  S_MINUTE,
  S_COUNT
};

struct SettingMeta {
  const char* title;
  const char* unit;
  int16_t min;
  int16_t max;
  int16_t step;
  int16_t def;
};

extern const SettingMeta SETTING_META[S_COUNT];
