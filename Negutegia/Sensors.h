#pragma once
#include <Adafruit_BME280.h>
#include "Types.h"

// BME280 (temperature + air humidity, I2C) and LDR (light, A1).
class Sensors {
 public:
  // Initialise and "calibrate": average several samples to seed the filters.
  void begin();
  // Read and filter; call every Cfg::SENSOR_PERIOD_MS.
  void update();
  const Readings& readings() const { return r_; }

 private:
  bool initBme();
  uint16_t readLuxRaw();

  Adafruit_BME280 bme_;
  Readings r_;
  uint32_t lastRetryMs_ = 0;
  float luxFilt_ = 0;
};
