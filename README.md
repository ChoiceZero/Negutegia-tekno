# Negutegia — greenhouse controller

C++ firmware for an **Arduino Mega 2560** that runs the greenhouse described by the project's
systems flow, UI flow, LCD design, I/O sheet and wiring schematic. The display is an
**SSD1306 128×64 OLED on I2C**.

## Installation

### Hardware

| Part | Notes |
|---|---|
| Arduino Mega 2560 | Genuine or clone; clones with a CH340 chip may need a driver on Windows or older macOS. |
| SSD1306 OLED, 128×64, I2C | Address 0x3C. |
| BME280 breakout, I2C | Address 0x76 (or 0x77); 3.3 V/5 V board. |
| LDR + 10 kΩ resistor | Divider on A1 (LDR to 5 V, resistor to GND). |
| 3 momentary buttons + 1 toggle switch | Wire to GND; internal pull-ups are used. |
| 4× NPN low-side drivers + relays/MOSFETs | Fans, LED strip, humidifier and pump run from a separate 12 V supply. |
| AC dimmer module (gate + zero-cross) | Heater, 230 V AC / 50 Hz. **Mains wiring is hazardous — only work on it unpowered.** |

See [Pinout](#pinout-from-the-wiring-schematic) for the exact connections. The Mega's 5 V
regulator must not feed the 12 V loads.

> **BME280 supply voltage:** the bare BME280 chip is a **3.3 V** part and must not be fed 5 V.
> Many breakout boards (like the one used here) add an on-board voltage regulator (step-down),
> so they can be powered from the Mega's **5 V** pin, which is what this
> project assumes. Check your board before wiring it: if it has no regulator, power it from
> 3.3 V instead and adapt the electronics accordingly. The firmware does not need any change.

> **Button debounce:** in this build the buttons are debounced in hardware, with a capacitor
> across each contact, so software debounce is off by default (`Cfg::SOFTWARE_DEBOUNCE = false`
> in `include/Config.h`) and the firmware keeps its usual settle filter (`DEBOUNCE_MS`).
> Without the capacitors, turn *Debounce softw.* ON in the system carousel (see
> [User interface](#user-interface-ui-flow--lcd-design)): the firmware then takes the first
> edge at once, ignores the pin for *Debounce denbora* (default 2 ms), and re-arms.

### Software dependencies

| Dependency | Version | Needed for |
|---|---|---|
| **PlatformIO Core** | latest | Builds and uploads the firmware. The VS Code *PlatformIO IDE* extension can be used instead of the CLI. |
| **Python** | 3.8 or newer | Required by PlatformIO Core. `python3 --version` checks it. |
| **USB serial driver** | — | Only for clone boards with a CH340/CH341 chip on Windows or older macOS; genuine Mega 2560 boards and current Linux kernels include the driver. |
| **USB cable** | data-capable | Power-only cables show no serial port. |

The firmware libraries are declared in [`platformio.ini`](platformio.ini) and installed
automatically on the first build — do **not** install them by hand:

| Library | Version | Purpose |
|---|---|---|
| Adafruit GFX Library | ^1.11.9 | Graphics primitives for the OLED. |
| Adafruit SSD1306 | ^2.5.9 | SSD1306 OLED driver. |
| Adafruit BME280 Library | ^2.2.4 | Temperature/humidity sensor driver. |
| Adafruit Unified Sensor | ^1.1.14 | Sensor abstraction required by the BME280 driver. |
| Adafruit BusIO | ^1.16.1 | I²C/SPI helpers required by the Adafruit drivers. |

### Install PlatformIO Core

```bash
pipx install platformio        # recommended: isolated install
# or, in a virtual environment / on Windows:
python3 -m pip install -U platformio

pio --version           # verify the install
```

Many Linux distributions (Debian/Ubuntu, Arch, Fedora, …) refuse a system-wide `pip` install
(PEP 668); use `pipx`, a virtual environment, or the official installer from
<https://platformio.org/install/cli>.

On Linux, add yourself to the group that owns the serial port, then log out and back in:

```bash
ls -l /dev/ttyACM0                 # check the owning group
sudo usermod -aG dialout "$USER"   # dialout, or uucp on Arch-based systems
```

### Get the source and build

```bash
git clone https://github.com/ChoiceZero/Negutegia-tekno.git
cd Negutegia-tekno

pio run                 # first build: downloads the AVR toolchain and libraries
pio run -t upload       # flash the Mega
pio device monitor      # serial log, 115200 baud
```

The first build needs an internet connection; later builds work offline. PlatformIO picks the
board and framework from `platformio.ini`, so no board selection is needed.

If more than one serial port is present, pass it explicitly:

```bash
pio run -t upload --upload-port /dev/ttyACM0   # Linux/macOS
pio run -t upload --upload-port COM3           # Windows
pio device monitor --port /dev/ttyACM0
```

### Troubleshooting

| Symptom | Fix |
|---|---|
| `pio: command not found` | Add PlatformIO's install directory to `PATH` or reopen the shell; reinstall with `pipx install platformio` (or `pip` inside a virtual environment). |
| `Permission denied` on `/dev/ttyACM0` | Add yourself to the `dialout` group (or `uucp` on Arch-based systems) and log in again. |
| No serial port appears | Use a data USB cable; install the CH340 driver for clone boards. |
| Library or toolchain download fails | Check the internet connection/proxy, then rerun `pio run`; `pio pkg install` re-fetches the libraries. |
| OLED stays blank | Check the I²C wiring; the firmware expects the panel at 0x3C (change `Cfg::OLED_ADDR` in `include/Config.h` if yours is strapped to 0x3D). |
| `BME280` reported as `ERR` | Check the sensor's I²C address (0x76/0x77) and solder joints. |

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

In **manual mode** each system follows its own ON/OFF switch in the UI (heater at 100 %).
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

All thresholds, hysteresis values and timings are in `include/Config.h` and `src/Types.cpp`.

## Simulator (no board needed)

The firmware can also run without a board: the same `firmware.hex` you would flash is executed on an
emulated ATmega2560 in the browser. The SSD1306 OLED, BME280, LDR, buttons, mains zero-cross and all
outputs are simulated, and an optional closed loop lets the heater, fans, humidifier and LEDs change
the simulated greenhouse.

### Simulator dependencies

| Dependency | Version | Needed for |
|---|---|---|
| **Node.js** | 18 or newer | Runs the emulator and its launcher. npm is bundled; check with `node --version`. |
| **avr8js** | installed automatically | AVR CPU core used by the emulator (npm dependency). |
| **PlatformIO Core** | latest | Builds `firmware.hex` if it is missing or older than the sources; see [Installation](#installation) above. |
| **Python** | 3.8 or newer | Required only when PlatformIO Core is used to build the firmware. |
| **Browser** | current Chrome, Edge or Firefox | Shows the OLED and the simulator controls. |

The simulator works on Windows, macOS and Linux. The launcher installs `avr8js` on first run, so no
manual `npm install` is needed. The first run needs an internet connection (npm and, if necessary,
the PlatformIO AVR toolchain).

### Quick start (one command)

From the repository root:

```bash
node simulator/run.mjs
```

or from the simulator directory:

```bash
cd simulator
npm start
```

The launcher:

1. checks the Node.js version,
2. runs `npm install` the first time,
3. builds the firmware with PlatformIO if `.pio/build/megaatmega2560/firmware.hex` is missing or
   older than `src/`, `include/` or `platformio.ini`,
4. starts the emulator on <http://127.0.0.1:8777/> (the next free port if that one is busy),
5. opens it in the browser. Press **Ctrl+C** to stop.

Launcher options:

```bash
node simulator/run.mjs --port 9000     # use another port
node simulator/run.mjs --rebuild       # force a firmware rebuild
node simulator/run.mjs --no-open       # do not open the browser
node simulator/run.mjs --hex some.hex  # run a specific firmware file
```

### Manual steps (if you prefer)

```bash
pio run                                # 1. build the firmware -> .pio/build/megaatmega2560/firmware.hex
cd simulator
npm install                            # 2. install avr8js
npm run sim                            # 3. start (env: PORT=8777, HEX=../.pio/build/megaatmega2560/firmware.hex)
```

Then open <http://127.0.0.1:8777/>. `PORT` and `HEX` are optional; a relative `HEX` is resolved
from the `simulator/` directory.

See [simulator/README.md](simulator/README.md) for the controls, how it works and limitations.
