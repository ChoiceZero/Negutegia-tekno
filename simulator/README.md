# Negutegia simulator

Runs the **real greenhouse firmware** (the same `firmware.hex` you would flash on the Arduino Mega 2560)
on an emulated ATmega2560, in your browser. No board needed.

![simulator](screenshot.png)

* **CPU**: [avr8js](https://github.com/wokwi/avr8js) (the AVR core used by Wokwi), with the Mega 2560
  peripherals wired up here: Timer0 (`millis`), Timer1 (AC dimmer), TWI/I²C, ADC, USART, EEPROM, INT3.
* **Simulated hardware** (`devices.mjs`, `sim.mjs`):
  SSD1306 128×64 OLED (I²C 0x3C) · BME280 temperature/humidity (I²C 0x76) · LDR on A1 ·
  3 push buttons (D5/D6/D7) · manual-control switch (D4) · 50 Hz mains zero-cross on D18 ·
  outputs read from the emulated pins: fans D22, LED strip D23, humidifier D2, pump D3, dimmer gate D8.
* **Optional closed loop**: heater, fans, humidifier and LEDs change the simulated greenhouse, so you can watch
  the control logic react (switch it off to set the sensor values by hand).

## Requirements and installation

Requirements, dependencies, and the one-command / manual installation steps are in the
[main README](../README.md#simulator-no-board-needed).

## Using it

| Control | What it does |
|---|---|
| **◀ atzera / OK / aurrera ▶** (or `←` `Enter` `→`) | The three buttons. Hold **OK** for ~1 s for the long press (manual mode). Clicks are held for at least 80 ms so they clear the firmware's 30 ms debounce. |
| **Manual control switch** (or `M`) | The D4 switch: on = manual mode. |
| **Outside temperature / humidity / daylight** | What the BME280 and LDR measure (target values when the closed loop is on). |
| **Closed loop** | Heater raises the temperature, fans cool and dry, humidifier raises humidity, LED strip adds 150 lx. |
| **230 V mains present** | Untick to stop the zero-cross pulses (the dimmer then reports no mains). |
| **BME280 connected** | Untick to NACK the sensor and test the fail-safe / re-init path. |
| **Simulation speed** | 1× real time or 2×. |

Things to try (default settings: cool ≥ 28 °C, heat ≤ 18 °C, humidify ≤ 60 %, light ≤ 300 lx):

* Outside temperature to ~8 °C → heater turns on (`BEROTZEN`, ~70–80 % power, gate fires ~3 ms after each zero-cross).
* Outside temperature to 40 °C → fans (`HOZTEN`).
* Humidity slider to 30 % → humidifier. Daylight to ~50 lx → LED strip.
* `atzera` on the home screen → settings carousel; `OK` edits a value; hold `OK` → manual mode.

There is also a JSON snapshot at `/state` (handy for scripted checks) and a POST endpoint `/api`.

## How it works

```
browser  <── SSE (OLED frame, pins, serial) ──  sim.mjs  ── avr8js CPU (ATmega2560) ── firmware.hex
         ── POST /api (buttons, sliders) ──►      │
                                                  ├─ devices.mjs: SSD1306 + BME280 on the I²C bus
                                                  ├─ ADC channel 1 = LDR divider
                                                  ├─ GPIO: buttons in, relays/gate out, Z-C pulses (100 Hz) on D18
                                                  └─ simple thermal/humidity/light model
```

* The firmware is not modified. It is built from `src/` and `include/` with the normal `pio run`.
* The BME280 model returns registers computed from the requested temperature/humidity by inverting the
  datasheet compensation formulas, so the firmware's Adafruit driver reads back the same values.

## Limitations

* The emulator is CPU-bound at roughly 1–2× real time, so long timers (e.g. the 12 h irrigation interval)
  cannot be fast-forwarded. Change *Ureztatze tartea* / *iraupena* in the settings menu to test irrigation.
* Peripheral models are simplified: no I²C bus timing, no watchdog reset, no analog noise.
* A pass here is not a substitute for testing on the real board and mains wiring.
* The simulator reads the pins/ports used by *this* firmware (see `Config.h`). If you change the pinout, update
  the pin map in `sim.mjs` too.

## Files

| File | Purpose |
|---|---|
| `run.mjs` | One-command launcher (install, build, start, open browser) |
| `sim.mjs` | Emulator, pin/ADC/EEPROM wiring, physics model, HTTP server |
| `devices.mjs` | SSD1306 and BME280 I²C device models |
| `index.html` | Browser UI |
| `package.json` | npm manifest (single dependency: `avr8js`) |
