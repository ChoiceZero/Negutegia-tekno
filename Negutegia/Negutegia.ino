// ===========================================================================
//  Negutegia — greenhouse controller for Arduino Mega 2560
//
//  Sensors : BME280 (I2C)  — air temperature + humidity
//            LDR on A1     — light level (lux estimate)
//  Inputs  : manual-control switch (D4), buttons atzera/OK/aurrera (D5-D7)
//  Outputs : fans (D22), LED strip (D23), humidifier (D2), pump relay (D3),
//            AC dimmer + heater (gate D8, zero-cross D18)
//  Display : SSD1306 OLED 128x64 (I2C)
// ===========================================================================
#include <Arduino.h>
#include <Wire.h>
#include <avr/wdt.h>
#include <Adafruit_SSD1306.h>

#include "Actuators.h"
#include "Buttons.h"
#include "Config.h"
#include "Controller.h"
#include "Sensors.h"
#include "SettingsStore.h"
#include "SoftClock.h"
#include "Ui.h"

namespace {
Adafruit_SSD1306 display(Cfg::OLED_W, Cfg::OLED_H, &Wire, -1);
SoftClock softClock;
SettingsStore settings(softClock);
Sensors sensors;
Actuators actuators;
Controller controller(actuators, settings);
Ui ui(display, controller, actuators, settings, softClock, sensors);

Button btnBack, btnOk, btnFwd, manualSwitch;
uint32_t lastSensorMs = 0;

void logStatus() {
  const Readings& r = sensors.readings();
  Serial.print(F("T="));
  Serial.print(r.tempC, 1);
  Serial.print(F("C RH="));
  Serial.print(r.humidity, 1);
  Serial.print(F("% lux="));
  Serial.print(r.lux);
  Serial.print(F(" bme="));
  Serial.print(r.bmeOk ? F("ok") : F("ERR"));
  Serial.print(F(" mode="));
  Serial.print(controller.manualMode() ? F("MAN") : F("AUTO"));
  Serial.print(F(" out="));
  for (uint8_t i = 0; i < ACT_COUNT; i++) Serial.print(actuators.isOn(static_cast<Act>(i)) ? '1' : '0');
  Serial.print(F(" heat%="));
  Serial.println(actuators.isOn(ACT_HEAT) ? actuators.heaterPower() : 0);
}
}  // namespace

void setup() {
  // Outputs first, so every load is OFF as early as possible
  actuators.begin();

  Serial.begin(115200);
  Serial.println(F("Negutegia starting"));

  Wire.begin();
  Wire.setClock(Cfg::I2C_CLOCK_HZ);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);  // never hang on a stuck I2C bus
#endif

  if (!ui.begin()) Serial.println(F("OLED not found"));
  ui.showSplash(F("Kalibratzen..."));

  // Hasiera fasea: sensors calibrated and read, clock, manual control off
  settings.begin();
  sensors.begin();
  if (!sensors.readings().bmeOk) Serial.println(F("BME280 not found"));
  controller.begin();

  btnBack.begin(Pins::BTN_BACK);
  btnOk.begin(Pins::BTN_OK);
  btnFwd.begin(Pins::BTN_FWD);
  manualSwitch.begin(Pins::MANUAL_SWITCH);

  lastSensorMs = millis();
  wdt_enable(WDTO_2S);  // reset if the loop ever stalls (heaters are on mains)
}

void loop() {
  wdt_reset();
  const uint32_t now = millis();
  softClock.update();

  Button::lockoutMs = settings.get(S_SW_DEBOUNCE) ? settings.get(S_DEBOUNCE_MS) : 0;

  // Physical manual switch: each flip sets manual mode ON/OFF
  uint8_t ev = manualSwitch.update(now);
  if (ev & Button::PRESS) controller.setManualMode(true);
  if (ev & Button::RELEASE) controller.setManualMode(false);

  // Buttons: atzera / OK / aurrera
  ev = btnBack.update(now);
  if (ev & Button::PRESS) ui.handle(Ui::IN_BACK, false);
  if (ev & Button::REPEAT) ui.handle(Ui::IN_BACK, true);

  ev = btnFwd.update(now);
  if (ev & Button::PRESS) ui.handle(Ui::IN_FWD, false);
  if (ev & Button::REPEAT) ui.handle(Ui::IN_FWD, true);

  ev = btnOk.update(now);
  if (ev & Button::SHORT) ui.handle(Ui::IN_OK, false);
  if (ev & Button::LONG) ui.handle(Ui::IN_OK_LONG, false);

  // Sensors
  if (now - lastSensorMs >= Cfg::SENSOR_PERIOD_MS) {
    lastSensorMs = now;
    sensors.update();
    logStatus();
  }

  // Systems flow + display
  controller.update(sensors.readings());
  ui.update(now);
}
