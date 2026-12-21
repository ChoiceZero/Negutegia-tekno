#pragma once
#include <Adafruit_SSD1306.h>
#include "Actuators.h"
#include "Controller.h"
#include "Sensors.h"
#include "SettingsStore.h"
#include "SoftClock.h"

// OLED (SSD1306 128x64, I2C) user interface — implements "Interfaz_diagrama"
// with the screens of "LCD diseinua 3".
//
//                 [aurrera] ^  Manual-control carousel (only if manual is ON)
//   Etxea (home) ----------------------------------------------
//                 [atzera]  v  Settings carousel -> value edit page
//   [OK] held on home  -> "KONTROL MANUALA" on/off page
//                         [atzera] v  System carousel (debounce, screen timeout)
//
// After the screen timeout without input the panel sleeps (off or screensaver);
// the next button press only wakes it.
class Ui {
 public:
  enum Input : uint8_t { IN_BACK, IN_OK, IN_OK_LONG, IN_FWD };

  Ui(Adafruit_SSD1306& d, Controller& ctl, const Actuators& act, SettingsStore& set,
     const SoftClock& clk, const Sensors& sens)
      : d_(d), ctl_(ctl), act_(act), set_(set), clk_(clk), sens_(sens) {}

  bool begin();
  void showSplash(const __FlashStringHelper* msg);
  void handle(Input in, bool repeat);
  void update(uint32_t now);  // timeouts + periodic redraw

 private:
  enum Screen : uint8_t { HOME, MANUAL_MODE, MANUAL_LIST, SETTINGS_LIST, SYS_LIST, SETTING_EDIT };

  void go(Screen s, uint8_t index = 0);
  void render();
  void drawHome();
  void drawManualMode();
  void drawManualList();
  void drawSettingsList();
  void drawSettingEdit();
  void drawScreensaver();

  // drawing helpers
  void centerText(const char* s, int16_t y, uint8_t size = 1, int16_t areaW = 128);
  void title(const char* s, int16_t y, int16_t areaW = 128);
  void chevronUp(int16_t cx, int16_t y);
  void chevronDown(int16_t cx, int16_t y);
  void chevronRight(int16_t x, int16_t cy);
  void toggle(int16_t cx, int16_t y, bool on);
  void formatValue(char* buf, size_t len, SettingId id, int16_t v) const;

  Adafruit_SSD1306& d_;
  Controller& ctl_;
  const Actuators& act_;
  SettingsStore& set_;
  const SoftClock& clk_;
  const Sensors& sens_;

  bool ok_ = false;
  Screen screen_ = HOME;
  uint8_t index_ = 0;       // item in the current carousel
  int16_t editValue_ = 0;   // value being edited
  bool dirty_ = true;
  bool asleep_ = false;     // screen timeout reached
  uint32_t lastInputMs_ = 0;
  uint32_t lastDrawMs_ = 0;
};
