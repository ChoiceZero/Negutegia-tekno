#include "Sensors.h"
#include <math.h>
#include "Config.h"

namespace {
float ema(float prev, float sample) {
  if (isnan(prev)) return sample;
  return prev + Cfg::EMA_ALPHA * (sample - prev);
}
}  // namespace

bool Sensors::initBme() {
  bool ok = bme_.begin(Cfg::BME_ADDR_PRIMARY) || bme_.begin(Cfg::BME_ADDR_SECONDARY);
  if (ok) {
    // Weather-station style: forced mode, low noise, low self-heating
    bme_.setSampling(Adafruit_BME280::MODE_FORCED, Adafruit_BME280::SAMPLING_X1,
                     Adafruit_BME280::SAMPLING_NONE, Adafruit_BME280::SAMPLING_X1,
                     Adafruit_BME280::FILTER_OFF);
  }
  return ok;
}

uint16_t Sensors::readLuxRaw() {
  // Average 16 ADC samples
  uint32_t acc = 0;
  for (uint8_t i = 0; i < 16; i++) acc += analogRead(Pins::LDR);
  float adc = acc / 16.0f;
  if (adc < 1.0f) return 0;           // LDR open / complete darkness
  if (adc > 1022.0f) adc = 1022.0f;   // avoid divide-by-zero

  // Divider: 5V - LDR - A1 - 10k - GND  =>  R_ldr = R_fixed * (1023 - adc) / adc
  float rLdr = Cfg::LDR_FIXED_OHMS * (1023.0f - adc) / adc;
  // R = R10 * (lux/10)^-gamma  =>  lux = 10 * (R10 / R)^(1/gamma)
  float lux = 10.0f * powf(Cfg::LDR_R_AT_10LUX / rLdr, 1.0f / Cfg::LDR_GAMMA);
  if (lux > 65000.0f) lux = 65000.0f;
  return static_cast<uint16_t>(lux);
}

void Sensors::begin() {
  pinMode(Pins::LDR, INPUT);
  r_.bmeOk = initBme();

  // Calibration phase ("Sentsoreak kalibratu eta irakurri")
  float tAcc = 0, hAcc = 0, lAcc = 0;
  uint8_t n = 0;
  for (uint8_t i = 0; i < Cfg::CALIBRATION_SAMPLES; i++) {
    if (r_.bmeOk && bme_.takeForcedMeasurement()) {
      float t = bme_.readTemperature();
      float h = bme_.readHumidity();
      if (!isnan(t) && !isnan(h)) {
        tAcc += t;
        hAcc += h;
        n++;
      }
    }
    lAcc += readLuxRaw();
    delay(50);
  }
  if (n > 0) {
    r_.tempC = tAcc / n;
    r_.humidity = hAcc / n;
  } else {
    r_.bmeOk = false;
  }
  luxFilt_ = lAcc / Cfg::CALIBRATION_SAMPLES;
  r_.lux = static_cast<uint16_t>(luxFilt_);
}

void Sensors::update() {
  // Light
  luxFilt_ = ema(luxFilt_, readLuxRaw());
  r_.lux = static_cast<uint16_t>(luxFilt_ + 0.5f);

  // Temperature + humidity
  if (!r_.bmeOk) {
    uint32_t now = millis();
    if (now - lastRetryMs_ >= Cfg::BME_RETRY_MS) {
      lastRetryMs_ = now;
      r_.bmeOk = initBme();
    }
    if (!r_.bmeOk) return;
  }
  if (!bme_.takeForcedMeasurement()) {
    r_.bmeOk = false;
    return;
  }
  float t = bme_.readTemperature();
  float h = bme_.readHumidity();
  if (isnan(t) || isnan(h) || h < 0.0f || h > 100.0f || t < -40.0f || t > 85.0f) {
    r_.bmeOk = false;
    return;
  }
  r_.tempC = ema(r_.tempC, t);
  r_.humidity = ema(r_.humidity, h);
}
