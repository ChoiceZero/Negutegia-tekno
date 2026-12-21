# Negutegia — greenhouse controller

C++ firmware for an **Arduino Mega 2560** that runs the greenhouse described by the project's
systems flow, UI flow, LCD design, I/O sheet and wiring schematic. The display is an
**SSD1306 128×64 OLED on I2C**.

## Build & upload (Arduino IDE)

1. Open `Negutegia/Negutegia.ino` in the Arduino IDE. The other `.ino` and `.h` files in the
   folder open as tabs and are compiled together with it.
2. Install the libraries with the Library Manager: Adafruit GFX, Adafruit SSD1306,
   Adafruit BME280, Adafruit Unified Sensor, Adafruit BusIO.
3. Select **Tools → Board → Arduino Mega or Mega 2560** and the right port, then **Upload**.
4. Serial Monitor at 115200 baud shows the status log.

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

> **BME280 supply voltage:** the bare BME280 chip is a **3.3 V** part and must not be fed 5 V.
> Many breakout boards (like the one used here) add an on-board voltage regulator (step-down),
> so they can be powered from the Mega's **5 V** pin, which is what this
> project assumes. Check your board before wiring it: if it has no regulator, power it from
> 3.3 V instead and adapt the electronics accordingly. The firmware does not need any change.

> **Button debounce:** in this build the buttons are debounced in hardware, with a capacitor
> across each contact, so software debounce is off by default (`Cfg::SOFTWARE_DEBOUNCE = false`
> in `Negutegia/Config.h`) and the firmware keeps its usual settle filter (`DEBOUNCE_MS`).
> Without the capacitors, turn *Debounce softw.* ON in the system carousel (see
> [User interface](#user-interface-ui-flow--lcd-design)): the firmware then takes the first
> edge at once, ignores the pin for *Debounce denbora* (default 2 ms), and re-arms.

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

            ^ [aurrera]   HOME
  KONTROL MANUALA — manual mode ON/OFF ([OK] = toggle)
            v [atzera]    System carousel: Debounce softw., Debounce denbora, Beti piztuta,
                          Pantaila min., Pantaila seg., Pantaila modua → [OK] → edit page
```

- The manual-control carousel is only reachable while manual mode is ON.
- Pressing back at the first element of a carousel returns to where it was opened from.
- Manual mode can be switched from the UI page or with the physical switch on D4
  (each flip of the switch sets manual mode to the switch position). Manual mode is OFF at start-up.
- After 30 s without input the UI returns home and discards any unfinished edit.
- Settings (except the clock) are stored in EEPROM. Setpoints saved by older firmware are kept
  after an update; the system settings start at their defaults.
- **Burn-in protection:** after *Pantaila min.* + *Pantaila seg.* without input (default 5 min;
  0 min 0 s = never) the screen sleeps, unless *Beti piztuta* (keep awake) is ON.
  *Pantaila modua* chooses **ITZALI** (panel off) or **BABESA** (screensaver: a clock that
  moves every 5 s). The next button press only wakes it.

## Assumptions to review

- **Soil moisture:** the systems flow irrigates on soil moisture, but the wiring has no soil
  sensor, so irrigation runs on a timer (interval + duration, set from the UI; interval 0 = off).
- **Clock:** there is no RTC module; the time is kept in software and is reset to 12:00 after a
  power cut. Set it from the settings carousel (*Ordua*, *Minutuak*).
- **Light:** lux is estimated from the LDR with GL55xx datasheet constants (`Config.h`);
  keep the LDR out of the LED strip's light.
- **Mains:** dimmer timing assumes 50 Hz.

All thresholds, hysteresis values and timings are in `Negutegia/Config.h` and `Negutegia/Types.ino`.
