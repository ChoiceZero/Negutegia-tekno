#pragma once
#include "Actuators.h"
#include "SettingsStore.h"
#include "Types.h"

// Implements the systems flow chart:
//   Kontrol automatikoa? BAI -> threshold decisions per system
//                        EZ  -> each system follows its manual switch (UI)
class Controller {
 public:
  Controller(Actuators& act, const SettingsStore& settings) : act_(act), settings_(settings) {}
  void begin();
  void update(const Readings& r);

  bool manualMode() const { return manual_; }
  void setManualMode(bool on);
  bool manualCommand(Act a) const { return manualCmd_[a]; }
  void toggleManualCommand(Act a);

 private:
  void runAutomatic(const Readings& r, uint32_t now);
  void runManual(uint32_t now);

  Actuators& act_;
  const SettingsStore& settings_;
  bool manual_ = false;             // "Kontrol manuala off" at start-up
  bool manualCmd_[ACT_COUNT] = {};
  uint32_t pumpOnSinceMs_ = 0;
  uint32_t lastIrrigationMs_ = 0;
};
