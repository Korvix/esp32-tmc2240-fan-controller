# TMC2240 Fan Controller (ESP32-C3)

Smart cooling-fan controller for **TMC2240 stepper drivers** on Klipper / Moonraker 3D
printers (built for the **Snapmaker U1**, works on any printer exposing the drivers over
Moonraker).

It runs on a tiny **ESP32-C3 Super Mini** and drives a 4-pin PWM fan (e.g. **Noctua
NF-A6x25 5V PWM**). It reads the driver temperatures from Moonraker and uses a smooth
**PI controller** to hold the drivers at a target temperature — instead of letting them
spike to ~90 °C and instead of crude on/off blasting. When the printer isn't printing, the
fan stays off.

Everything is configured from a built-in **web interface** (English / Polish, three
difficulty levels) with live charts, contextual help, a manual fan test, and over-the-air
firmware updates.

> ⚡ **Easiest install:** open the **[web installer](https://korvix.github.io/esp32-tmc2240-fan-controller/)**
> in Chrome or Edge and click *Install* — no software needed. (Details below.)

---

## Screenshots

| Simple | Standard | Advanced |
|:------:|:--------:|:--------:|
| [![Simple view](docs/images/simple.png)](docs/images/simple.png) | [![Standard view](docs/images/standard.png)](docs/images/standard.png) | [![Advanced view](docs/images/advanced.png)](docs/images/advanced.png) |
| Beginner-friendly: just a target temperature | Live charts + common options | Full PID tuning, diagnostics & event log |

*The interface is bilingual (English / Polish) and shows live data straight from the printer.
Click any image to enlarge.*

---

## Features

- 🎯 **Target-temperature control** — set one number, the fan modulates its speed (PI loop)
  to keep the drivers there.
- 😴 **Idle = off** — when the printer isn't printing (drivers report `null`), the fan stops.
- 🛟 **Failsafe** — if contact with the printer is lost mid-print, the fan defaults to 100 %.
- 🌐 **Web UI** with three levels: **Simple** (just a target temperature), **Standard**
  (charts, basic options), **Advanced** (full PID, diagnostics, raw data, logs).
- ❓ **Built-in help** — every tricky setting has a “?” explaining what it does.
- 🌍 **Bilingual UI** — English by default, switchable to Polish.
- 📈 **Live charts** — temperature, fan %, RPM (no external libraries, works offline).
- 🧪 **Manual fan test** — force a speed for 10 s to check wiring and RPM without printing.
- 🔄 **OTA updates** — from the browser (`/update`) or over Wi-Fi from PlatformIO.
- 💾 **Persistent settings** — stored on the device (survive reboots).

---

## Hardware

| You need | Notes |
|----------|-------|
| ESP32-C3 Super Mini | the controller board |
| 4-pin PWM fan, 5 V | e.g. Noctua NF-A6x25 5V PWM |
| 5 V power (USB or supply) | the Super Mini's 5V pin powers the fan |
| 3–4 jumper wires | to connect the fan |

The ESP32-C3 runs at **3.3 V logic**. A small solder header is all the assembly needed.

### Wiring

| Noctua wire | Colour | ESP32-C3 Super Mini | Notes |
|-------------|--------|---------------------|-------|
| +5V | yellow | **5V** pin | ~0.25 A |
| GND | black | **GND** pin | common ground |
| PWM | blue | **GPIO4** | 25 kHz, 3.3 V |
| Tacho | green | **GPIO3** | internal pull-up, 2 pulses/rev |

- **Power:** an external 5 V supply on the **5V** pin is recommended (3–6 V allowed). When
  using external power, **don't** also connect USB. Use USB only for the first flash / debug.
- **PWM level:** Noctua fans normally accept the 3.3 V signal fine. If low-speed control is
  unstable, add a 3.3→5 V level shifter on the PWM line (no firmware change needed).
- **LED:** the on-board LED blinks when Wi-Fi is missing or in failsafe, and is solid while
  the fan runs.

---

## 3D-printed parts

Five parts, all printed in PLA, no supports needed:

| Part | Purpose |
|------|---------|
| Fan duct / tunnel | channels airflow onto the stepper driver heatsinks |
| ESP32-C3 enclosure | houses the controller board |
| Magnetic fan bracket | mounts the Noctua fan at the side vent |
| Magnetic dust filter + mount | keeps dust out of the vent |
| Cable guide | routes the fan/tacho wiring cleanly |

Everything attaches to the printer with **nano (double-sided gel) tape** — no drilling, no
screws, no permanent modification. Remove it any time and the printer is back to stock.

Model files: **[MakerWorld](https://makerworld.com/pl/models/2999495-snapmaker-u1-stepper-driver-cooling-fan-mod)** · **[Printables](https://www.printables.com/model/1769710-snapmaker-u1-smart-stepper-driver-cooling-fan-mod)**

---

## Installation

### Option A — Web installer (easiest, no tools)

1. Open the **[web installer](https://korvix.github.io/esp32-tmc2240-fan-controller/)**
   in **Chrome** or **Edge** on a desktop.
2. Plug in the ESP32-C3 via USB and click **Install**.
3. Pick the board's serial port and wait for it to finish.

You can also flash the merged binary manually with
[esptool-js](https://espressif.github.io/esptool-js/): add
`fan-controller-lowtx.bin` (from the [latest release](https://github.com/Korvix/esp32-tmc2240-fan-controller/releases/latest))
at offset `0x0` and program.

There are two builds: `fan-controller-lowtx.bin` (recommended — Wi-Fi transmit power
reduced to 8.5 dBm, which fixes an invisible setup hotspot on many Super Mini clones with
a poorly matched antenna) and `fan-controller-fulltx.bin` (default full power). In
PlatformIO they are the `esp32-c3-super-mini` and `esp32-c3-super-mini-fulltx` environments.

### Option B — PlatformIO (for developers)

```bash
git clone https://github.com/Korvix/esp32-tmc2240-fan-controller.git
cd esp32-tmc2240-fan-controller
pio run -t upload -t monitor
```

Requires [PlatformIO](https://platformio.org/). The project uses the official
`espressif32` platform (Arduino core 2.x); the web server and OTA are built on the
framework's built-in components, so the only external libraries are ArduinoJson and
WiFiManager.

---

## First-time setup

1. After flashing, the board creates a Wi-Fi hotspot named **`FanCtl-Setup`**.
2. Connect a phone/laptop to it — a captive setup page opens.
3. Select your Wi-Fi network and enter the password.
4. In the same form, set your **Printer IP address** and **Moonraker port** (default `7125`).
5. The board joins your network and prints its IP on the USB serial monitor. Open
   `http://<device-ip>/` in a browser to reach the dashboard.

> The printer address can also be changed later in the dashboard (Standard level).
> The portal fields only appear on first setup or after **Reset Wi-Fi**.

---

## Using the dashboard

A level switcher at the top (remembered in your browser):

| Level | For whom | Shows |
|-------|----------|-------|
| **Simple** | beginners | driver temp, target, fan %, RPM, fan test, target temperature + min speed, firmware update |
| **Standard** | typical users | + charts, Wi-Fi/Moonraker status, Temp X/Y, max speed, failsafe, printer address, reset Wi-Fi |
| **Advanced** | power users | + full PID (Kp/Ki), hysteresis bands, EMA, kickstart, diagnostics table, raw JSON, event log |

### Tuning guide

1. Set a **Target temperature** (e.g. 60–70 °C) and start a real print.
2. If the temperature **oscillates** around the target → lower `Kp` or `Ki`.
3. If it reacts **too slowly / overshoots** the target → raise `Kp`.
4. The Advanced **Diagnostics** panel shows `err / P / I` live, so you can see exactly why
   the fan is doing what it does.
5. If the board **restarts on its own**, check the last reset reason there: `BROWNOUT` points
   to the power supply or wiring, `PANIC` / `*_WDT` to a firmware crash or hang, `POWERON` to
   a full power loss. The firmware version is in the page footer.

Every setting in the form has a **“?”** button with a plain-language explanation.

---

## How it works

- **Data source:** the controller polls Moonraker over HTTP every ~2 s (configurable):
  `GET /printer/objects/query?tmc2240 stepper_x&tmc2240 stepper_y`, and reads
  `result.status["tmc2240 stepper_x"].temperature` (and `stepper_y`). Simple, stateless and
  robust to printer/Wi-Fi restarts — driver temperature changes slowly, so a websocket
  subscription isn't worth the extra complexity on a small MCU.
- **Print detection:** if any driver temperature is non-`null`, the printer is treated as
  printing. Idle → fan off.
- **Control:** a reverse-acting PI loop drives the fan from the **max** of the two driver
  temperatures (smoothed). A minimum running speed and an optional kickstart pulse keep the
  fan from stalling at low duty; an off/on hysteresis band prevents rapid on/off cycling.
- **PWM:** 25 kHz on GPIO4 (LEDC, 10-bit). **Tacho** is counted on GPIO3 for RPM readout.

### Project layout

```
platformio.ini            PlatformIO config + libraries + OTA
src/
  main.cpp                boot, Wi-Fi (WiFiManager), loop scheduling, failsafe logic
  Config.{h,cpp}          settings + persistent storage (NVS)
  MoonrakerClient.{h,cpp} HTTP query + JSON parsing
  FanController.{h,cpp}   PWM (LEDC 25 kHz), PI controller, kickstart, RPM, manual test
  WebUI.{h,cpp}           web server + REST API + browser OTA
  web_assets.h            dashboard (HTML/CSS/JS, bilingual)
  LiveState.h             shared state for the UI
  EventLog.h              in-RAM event log (also mirrored to USB serial)
  ResetInfo.{h,cpp}       last reset reason + reset counters (NVS)
  Version.h               firmware version (keep in step with docs/manifest*.json)
docs/                     GitHub Pages web installer (ESP Web Tools)
```

---

## OTA (wireless firmware updates)

- **Browser:** open `http://<device-ip>/update`, choose a `firmware.bin` and upload.
- **PlatformIO over Wi-Fi:** `pio run -e ota -t upload --upload-port <device-ip>`
  (the binary is at `.pio/build/esp32-c3-super-mini/firmware.bin`).

---

## License

[MIT](LICENSE) — free to use, modify and distribute.

## Acknowledgements

Built with [PlatformIO](https://platformio.org/),
[ArduinoJson](https://arduinojson.org/),
[WiFiManager](https://github.com/tzapu/WiFiManager) and
[ESP Web Tools](https://esphome.github.io/esp-web-tools/).
