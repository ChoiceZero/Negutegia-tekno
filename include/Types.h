#pragma once
#include <Arduino.h>

// Actuator systems (same order as the systems flow chart)
enum Act : uint8_t {
  ACT_COOL = 0,   // Hoztu      -> fans
  ACT_HEAT,       // Berotu     -> AC dimmer + heater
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
  S_SYS_FIRST,      // ---- system carousel (from the KONTROL MANUALA page)
  S_SW_DEBOUNCE = S_SYS_FIRST,  // 0/1 -> software lockout debounce for the buttons
  S_DEBOUNCE_MS,    // ms   -> lockout time
  S_SCREEN_AWAKE,   // 0/1  -> 1 = keep the screen awake (never sleep)
  S_SCREEN_MIN,     // min  -> screen timeout, minutes part (0 min 0 s = never)
  S_SCREEN_SEC,     // s    -> screen timeout, seconds part
  S_SCREEN_SAVER,   // 0/1  -> 0 = screen off, 1 = screensaver
  S_PERSIST_COUNT,  // ---- values above are stored in EEPROM
  S_HOUR = S_PERSIST_COUNT,
  S_MINUTE,
  S_COUNT
};

// Items of the settings carousel below home: setpoints, then the clock
constexpr uint8_t USER_SETTING_COUNT = S_SYS_FIRST + (S_COUNT - S_PERSIST_COUNT);
constexpr uint8_t SYS_SETTING_COUNT = S_PERSIST_COUNT - S_SYS_FIRST;

struct SettingMeta {
  const char* title;
  const char* unit;
  int16_t min;
  int16_t max;
  int16_t step;
  int16_t def;
};

extern const SettingMeta SETTING_META[S_COUNT];
