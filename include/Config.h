#pragma once
// ---------------------------------------------------------------------------
// Hardware configuration — taken from "arduino_mega_greenhouse_schematic.svg"
// (the schematic supersedes the I/O sheet: it moves fans/LEDs off D0/D1,
//  which are the USB serial pins, to D22/D23, and adds the dimmer Z-C pin).
// ---------------------------------------------------------------------------
#include <Arduino.h>

namespace Pins {
// I2C bus (BME280 + OLED): SDA = 20, SCL = 21 (hardware TWI, used by Wire)

// Analog inputs
constexpr uint8_t LDR = A1;            // LDR (to 5V) + 10k (to GND) divider

// Digital inputs — all switch to GND, internal pull-ups enabled
constexpr uint8_t MANUAL_SWITCH = 4;   // Kontrol manuala interruptorea
constexpr uint8_t BTN_BACK = 5;        // Botoi 1  -> [atzera]  / behera / -1
constexpr uint8_t BTN_OK = 6;          // Botoi 2  -> [OK]
constexpr uint8_t BTN_FWD = 7;         // Botoi 3  -> [aurrera] / gora   / +1

// Digital outputs (NPN low-side drivers from the 12V rail, active HIGH)
constexpr uint8_t FANS = 22;           // Haizegailuak (hoztu)
constexpr uint8_t LED_STRIP = 23;      // LED zerrenda (argiztatu)
constexpr uint8_t HUMIDIFIER = 2;      // Hezegailua (hezetu)
constexpr uint8_t PUMP_RELAY = 3;      // Ur ponparen errelea (ureztatu)

// AC dimmer (heater, 230V) — gate (PWM) + zero-cross input
constexpr uint8_t DIMMER_GATE = 8;
constexpr uint8_t DIMMER_ZC = 18;      // INT3
}  // namespace Pins

namespace Cfg {
// I2C
constexpr uint8_t OLED_ADDR = 0x3C;
constexpr uint8_t OLED_W = 128;
constexpr uint8_t OLED_H = 64;
constexpr uint8_t BME_ADDR_PRIMARY = 0x76;
constexpr uint8_t BME_ADDR_SECONDARY = 0x77;
constexpr uint32_t I2C_CLOCK_HZ = 400000UL;

// LDR -> lux conversion (GL55xx-type LDR, see README)
constexpr float LDR_FIXED_OHMS = 10000.0f;  // 10k to GND
constexpr float LDR_R_AT_10LUX = 15000.0f;  // datasheet R10
constexpr float LDR_GAMMA = 0.7f;           // datasheet gamma

// Sensor timing / filtering
constexpr uint32_t SENSOR_PERIOD_MS = 2000;
constexpr uint8_t CALIBRATION_SAMPLES = 10;
constexpr float EMA_ALPHA = 0.3f;           // smoothing of readings
constexpr uint32_t BME_RETRY_MS = 10000;    // re-init attempt if sensor lost

// Control hysteresis
constexpr float TEMP_HYST_C = 1.0f;
constexpr float HUM_HYST_PCT = 5.0f;
constexpr uint16_t LUX_HYST = 50;

// Heater power (dimmer)
constexpr uint8_t HEAT_MIN_POWER = 40;      // % when just below the setpoint
constexpr uint8_t HEAT_GAIN_PER_C = 30;     // % added per °C of error
constexpr uint8_t HEAT_MANUAL_POWER = 100;  // % in manual mode

// Mains / dimmer timing
constexpr uint16_t MAINS_HALF_PERIOD_US = 10000;  // 50 Hz
constexpr uint16_t DIMMER_MIN_DELAY_US = 500;     // 100 % power
constexpr uint16_t DIMMER_MAX_DELAY_US = 9000;    // ~1 % power
constexpr uint16_t DIMMER_GATE_PULSE_US = 100;

// Safety: manual pump auto-off
constexpr uint32_t PUMP_MANUAL_MAX_MS = 5UL * 60UL * 1000UL;

// Buttons
// Defaults; both can be changed from the UI (system carousel) and are kept in EEPROM.
// false: the buttons are debounced in hardware (RC capacitor); keep the
//        existing settle filter (input must be stable for DEBOUNCE_MS).
// true:  software lockout debounce: take the first edge at once, then ignore
//        the pin for DEBOUNCE_LOCKOUT_MS before re-arming.
constexpr bool SOFTWARE_DEBOUNCE = false;
constexpr uint16_t DEBOUNCE_MS = 30;
constexpr uint16_t DEBOUNCE_LOCKOUT_MS = 2;  // millis() ticks at 1 ms, so the real lockout is 1-2 ms
constexpr uint16_t LONG_PRESS_MS = 1000;    // "[OK] denbora bat"
constexpr uint16_t REPEAT_DELAY_MS = 500;
constexpr uint16_t REPEAT_RATE_MS = 150;

// UI
constexpr uint16_t UI_REFRESH_MS = 250;
constexpr uint32_t UI_TIMEOUT_MS = 30000;   // back to home after inactivity
// Burn-in protection defaults (UI-editable): sleep after this long without input
constexpr bool SCREEN_AWAKE = false;        // true = never sleep
constexpr uint8_t SCREEN_TIMEOUT_MIN = 5;
constexpr uint8_t SCREEN_TIMEOUT_SEC = 0;
constexpr bool SCREEN_SAVER = true;         // false = switch the panel off instead
constexpr uint16_t SCREEN_SAVER_MOVE_MS = 5000;
}  // namespace Cfg
