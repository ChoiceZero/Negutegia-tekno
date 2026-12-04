# Negutegia — greenhouse controller

C++ firmware for an **Arduino Mega 2560** that runs the greenhouse described by the project's
systems flow, UI flow, LCD design, I/O sheet and wiring schematic. The display is an
**SSD1306 128×64 OLED on I2C**.

## Build & upload (PlatformIO)

```bash
pio run                # build
pio run -t upload      # flash the Mega
pio device monitor     # serial log, 115200 baud
```

Libraries (installed automatically): Adafruit GFX, Adafruit SSD1306, Adafruit BME280, Adafruit Unified Sensor, Adafruit BusIO.

## Pinout (from the wiring schematic)

| Device | Pin | Notes |
|---|---|---|
| BME280 + OLED | SDA 20 / SCL 21 | I2C, BME280 at 0x76 (or 0x77), OLED at 0x3C |
| LDR | A1 | LDR to 5V, 10k to GND |
| Manual switch | D4 | to GND, internal pull-up |
| Button 1 — **[atzera]** | D5 | to GND, internal pull-up |
| Button 2 — **[OK]** | D6 | to GND, internal pull-up |
| Button 3 — **[aurrera]** | D7 | to GND, internal pull-up |
| Fans | D22 | NPN driver, 12V |
| LED strip | D23 | NPN driver, 12V |
| Humidifier | D2 | NPN driver, 12V |
| Pump relay | D3 | NPN driver, 12V |
| Dimmer (heater) | gate D8, Z-C D18 | 230V AC |

The schematic is used where it differs from the I/O sheet: fans/LEDs are on D22/D23
instead of D0/D1, which are the USB serial pins.

## Automatic control (systems flow)

| Condition | Action | Off again when |
|---|---|---|
| T ≥ *Tenp. maximoa* | **Hoztu** (fans) | T ≤ max − 1 °C |
| T ≤ *Tenp. minimoa* | **Berotu** (dimmer + heater, power proportional to error) | T ≥ min + 1 °C |
| RH ≤ *Hezetasun min.* | **Hezetu** (humidifier) | RH ≥ min + 5 % |
| every *Ureztatze tartea* hours | **Ureztatu** (pump) for *Ureztatze iraupena* s | — |
| lux ≤ *Argitasun min.* | **Argiztatu** (LED strip) | lux ≥ min + 50 lx |

If the BME280 fails, cooling, heating and humidifying are switched off and the sensor is
re-initialised every 10 s. A watchdog resets the board if the loop stalls.

In **manual mode** each system follows its own ON/OFF switch in the UI (heaters at 100 %).
The pump switches itself off after 5 minutes in manual mode.

## User interface (UI flow + LCD design)

```
            ^ [aurrera]   Manual controls carousel: Hoztea, Berotzea, Hezetzea,
                          Ureztatzea, Argiztatzea  ([OK] = ON/OFF)
  HOME  — readings, clock, running systems     [OK] held 1 s → KONTROL MANUALA ON/OFF
            v [atzera]    Settings carousel → [OK] → edit page
                          ([atzera] −, [aurrera] +, [OK] Ezarri)
```

- The manual-control carousel is only reachable while manual mode is ON.
- Pressing back at the first element of a carousel returns home.
- Manual mode can be switched from the UI page or with the physical switch on D4
  (each flip of the switch sets manual mode to the switch position). Manual mode is OFF at start-up.
- After 30 s without input the UI returns home and discards any unfinished edit.
- Settings (except the clock) are stored in EEPROM.

## Assumptions to review

- **Soil moisture:** the systems flow irrigates on soil moisture, but the wiring has no soil
  sensor, so irrigation runs on a timer (interval + duration, set from the UI; interval 0 = off).
- **Clock:** there is no RTC module; the time is kept in software and is reset to 12:00 after a
  power cut. Set it from the settings carousel (*Ordua*, *Minutuak*).
- **Light:** lux is estimated from the LDR with GL55xx datasheet constants (`Config.h`);
  keep the LDR out of the LED strip's light.
- **Mains:** dimmer timing assumes 50 Hz.

All thresholds, hysteresis values and timings are in `include/Config.h` and `src/Types.cpp`.

## Simulator (no board needed)

The firmware can be run in the browser on an emulated ATmega2560 (SSD1306 OLED, BME280, LDR, buttons,
mains zero-cross and all outputs simulated). Requirements: **Node.js 18+**, plus **PlatformIO Core**
if the firmware has not been built yet (`python -m pip install platformio`).

```bash
node simulator/run.mjs        # installs deps, builds the firmware if needed, starts and opens the browser
```

See [simulator/README.md](simulator/README.md) for installation, options, controls, how it works and limitations.
