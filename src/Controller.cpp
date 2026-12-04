#include "Controller.h"
#include "Config.h"

void Controller::begin() {
  lastIrrigationMs_ = millis();  // first irrigation one interval after boot
  act_.allOff();
}

void Controller::setManualMode(bool on) {
  if (on == manual_) return;
  manual_ = on;
  if (on) {
    // Bumpless transfer: manual switches start from the current outputs
    for (uint8_t i = 0; i < ACT_COUNT; i++) manualCmd_[i] = act_.isOn(static_cast<Act>(i));
    if (manualCmd_[ACT_IRRIGATE]) pumpOnSinceMs_ = millis();
  }
}

void Controller::toggleManualCommand(Act a) {
  if (!manual_ || a >= ACT_COUNT) return;
  manualCmd_[a] = !manualCmd_[a];
  if (a == ACT_IRRIGATE && manualCmd_[a]) pumpOnSinceMs_ = millis();
}

void Controller::update(const Readings& r) {
  uint32_t now = millis();
  if (manual_) {
    runManual(now);
  } else {
    runAutomatic(r, now);
  }
}

void Controller::runManual(uint32_t now) {
  // Safety: the pump never runs unattended for more than PUMP_MANUAL_MAX_MS
  if (manualCmd_[ACT_IRRIGATE] && now - pumpOnSinceMs_ >= Cfg::PUMP_MANUAL_MAX_MS) {
    manualCmd_[ACT_IRRIGATE] = false;
  }
  act_.setHeaterPower(Cfg::HEAT_MANUAL_POWER);
  for (uint8_t i = 0; i < ACT_COUNT; i++) act_.set(static_cast<Act>(i), manualCmd_[i]);
}

void Controller::runAutomatic(const Readings& r, uint32_t now) {
  const float tMax = settings_.get(S_TEMP_MAX);
  const float tMin = settings_.get(S_TEMP_MIN);
  const float hMin = settings_.get(S_HUM_MIN);
  const uint16_t luxMin = settings_.get(S_LUX_MIN);

  bool cool = act_.isOn(ACT_COOL);
  bool heat = act_.isOn(ACT_HEAT);
  bool humid = act_.isOn(ACT_HUMIDIFY);
  bool light = act_.isOn(ACT_LIGHT);

  if (r.bmeOk) {
    // T >= x gradu? -> HOZTU   (off again below x - hysteresis)
    if (r.tempC >= tMax) cool = true;
    else if (r.tempC <= tMax - Cfg::TEMP_HYST_C) cool = false;

    // T <= y gradu? -> BEROTU  (off again above y + hysteresis)
    if (r.tempC <= tMin) heat = true;
    else if (r.tempC >= tMin + Cfg::TEMP_HYST_C) heat = false;
    if (cool) heat = false;  // never heat and cool at the same time

    // Heater power proportional to how far below the band we are
    if (heat) {
      float err = (tMin + Cfg::TEMP_HYST_C) - r.tempC;
      float p = Cfg::HEAT_MIN_POWER + err * Cfg::HEAT_GAIN_PER_C;
      act_.setHeaterPower(static_cast<uint8_t>(constrain(p, Cfg::HEAT_MIN_POWER, 100.0f)));
    }

    // Aire hezetasuna <= x %? -> HEZETU
    if (r.humidity <= hMin) humid = true;
    else if (r.humidity >= hMin + Cfg::HUM_HYST_PCT) humid = false;
  } else {
    // No valid temperature/humidity: fail safe
    cool = heat = humid = false;
  }

  // Lur hezetasuna? -> UREZTATU
  // No soil-moisture sensor in the wiring: irrigate on a timer instead.
  const uint32_t everyMs = static_cast<uint32_t>(settings_.get(S_IRRIG_EVERY)) * 3600000UL;
  const uint32_t durMs = static_cast<uint32_t>(settings_.get(S_IRRIG_DUR)) * 1000UL;
  bool pump = act_.isOn(ACT_IRRIGATE);
  if (everyMs == 0) {
    pump = false;
  } else if (!pump && now - lastIrrigationMs_ >= everyMs) {
    pump = true;
    lastIrrigationMs_ = now;
  } else if (pump && now - lastIrrigationMs_ >= durMs) {
    pump = false;
  }

  // Argitasuna <= x? -> ARGIZTATU
  // Note: the LED strip adds light that the LDR sees, so the off threshold
  // uses a hysteresis band; place the LDR away from the strip.
  if (r.lux <= luxMin) light = true;
  else if (r.lux >= luxMin + Cfg::LUX_HYST) light = false;

  act_.set(ACT_COOL, cool);
  act_.set(ACT_HEAT, heat);
  act_.set(ACT_HUMIDIFY, humid);
  act_.set(ACT_IRRIGATE, pump);
  act_.set(ACT_LIGHT, light);
}
