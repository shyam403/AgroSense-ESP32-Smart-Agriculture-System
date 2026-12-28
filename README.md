# 🌱 AgroSense ESP32 — Intelligent Smart Agriculture & Automated Irrigation System

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)
![Platform: ESP32](https://img.shields.io/badge/Platform-ESP32-blue.svg)
![Framework: Arduino](https://img.shields.io/badge/Framework-Arduino-00979D.svg)
![Build: PlatformIO](https://img.shields.io/badge/Build-PlatformIO-orange.svg)
![Status: Build-verified](https://img.shields.io/badge/Status-Build--verified-green.svg)

**Monitor soil, water only when needed, watch it from anywhere.**

AgroSense ESP32 is a complete smart-agriculture node: it measures soil
moisture, air temperature, humidity and light intensity, automatically drives
a relay-controlled water pump with hard safety timeouts, shows everything on
a local OLED, publishes telemetry over MQTT, accepts remote commands, sleeps
deeply to save power, and updates itself over the air. It runs — and was
developed and validated — without physical hardware using a full Wokwi
simulation, so every behaviour below can be reproduced in your browser.

> **Honesty note:** no physical ESP32, PCB, enclosure print, interactive
> Wokwi session, or live-cloud test is claimed in this repository. The
> firmware binary shipped for the simulation is the verified PlatformIO
> build, and everything else is listed per-test (PASS / NOT EXECUTED) in
> [FINAL_TEST_REPORT.md](FINAL_TEST_REPORT.md).

---

## ✨ Features

- 📊 Soil moisture (capacitive probe), temperature + humidity (DHT22), light (LDR) — calibrated, averaged, moving-average filtered, range-validated
- 🚰 Automatic irrigation with hysteresis, 60 s pump safety timeout, 30 s cooldown, sensor-failure lockout; full MANUAL override
- 🖥️ SSD1306 OLED with 4 rotating pages (sensors / pump / network / status)
- 📶 WiFi with non-blocking reconnect — irrigation keeps working offline
- 📡 MQTT telemetry (JSON, 5 s) + validated commands (`pump_on`, `set_threshold`, `auto`, `sleep`, …)
- 🧵 True FreeRTOS multitasking: 5 pinned tasks, mutex snapshots, command queue
- 🔋 Deep sleep with GPIO-button (ext0) + RTC-timer wake-up and wake-cause reporting
- 🔄 OTA firmware updates (dual app partitions, rollback-safe)
- 🌐 Browser dashboard: live/demo modes, charts, controls, event log, dark theme
- 🧪 Wokwi simulation, PCB design specification, parametric 3D enclosure, automated tests + CI

## 🛠️ Technology stack

| Layer | Tech |
|---|---|
| MCU / boards | ESP32-WROOM-32 / DevKit V1 |
| Firmware | C++17, Arduino framework, PlatformIO, FreeRTOS |
| Libraries | DHT sensor, Adafruit SSD1306/GFX, PubSubClient, ArduinoJson, ArduinoOTA |
| Comms | WiFi STA, MQTT (TCP) on device; MQTT.js over WebSockets in browser |
| Dashboard | HTML5, CSS3, vanilla JS, Chart.js (CDN) |
| Simulation | Wokwi (ESP32, DHT22, SSD1306, potentiometers as soil/LDR, LED as relay/pump) |
| Hardware design | KiCad-ready specification + BOM, OpenSCAD parametric enclosure |

## 🏗️ System architecture

```mermaid
flowchart TB
    SOIL[Soil probe] & DHT[DHT22] & LDR[LDR] --> HAL[Sensor HAL + calibration]
    HAL --> IRR[Irrigation control<br/>hysteresis · timeout · lockout]
    IRR --> RELAY[Relay driver] --> PUMP[Water pump]
    HAL --> OLED[SSD1306 OLED]
    NET[WiFi + MQTT + OTA] <--> BROKER[MQTT broker]
    BROKER <--> DASH[Browser dashboard]
    IRR -.->|commands via queue| NET
```

Full diagrams (data flow, FreeRTOS interaction, irrigation & deep-sleep
flowcharts, MQTT sequence): [docs/architecture/architecture.md](docs/architecture/architecture.md) ·
[docs/flowcharts/flowcharts.md](docs/flowcharts/flowcharts.md) ·
circuit view: [docs/circuit-diagrams/agrosense-schematic.svg](docs/circuit-diagrams/agrosense-schematic.svg)

## 🔌 Hardware & GPIO map

| Component | GPIO | Notes |
|---|---|---|
| Soil moisture AO | 34 | ADC1 input-only — WiFi-safe |
| LDR divider tap | 35 | ADC1 input-only — WiFi-safe |
| DHT22 DATA | 4 | 10 kΩ pull-up to 3V3 |
| Relay driver | 26 | via transistor + flyback diode; pump on separate supply |
| OLED SDA / SCL | 21 / 22 | I2C 0x3C |
| Wake button | 33 | RTC pin, ext0 deep-sleep wake, to GND |
| Status LED | 25 | solid = WiFi up, blink = down |

⚠️ **Safety:** never power a pump from an ESP32 GPIO. The pump runs from its
own certified supply through the relay contacts (see schematic spec).
Soil probes should be powered from 3V3 so AO stays within ADC range.

Virtual BOM (Wokwi): ESP32 DevKit V1, DHT22, SSD1306, 2× potentiometers
(soil + light substitutes), pushbutton, red LED + 220 Ω (relay/pump
substitute), green LED + 220 Ω (status). Real-world BOM with quantities:
[hardware/bill-of-materials.csv](hardware/bill-of-materials.csv).

## 📁 Repository structure

```
AgroSense-ESP32-Smart-Agriculture-System/
├── firmware/        PlatformIO project (src/, include/, partitions.csv)
├── simulation/      Wokwi diagram.json + wokwi.toml
├── dashboard/       index.html, css/, js/ (demo simulator + live MQTT)
├── hardware/        PCB spec, pin maps, BOM, OpenSCAD enclosure
├── docs/            architecture, API, report, manual, troubleshooting
├── tests/           host logic tests + whole-project validator
├── .github/workflows/ci.yml
├── FINAL_TEST_REPORT.md
└── README.md
```

## 🚀 Quick start

### 1 · Simulate (no hardware, ~2 minutes)

```bash
cd firmware && pio run            # build firmware.bin
```

Then open the `simulation/` folder with the Wokwi VS Code extension (or
wokwi.com) and start the simulation. Drag the **soil slider** below 35 % →
pump LED on; above 43 % → off. Full guide: [simulation/README.md](simulation/README.md).

### 2 · Dashboard

Open [dashboard/index.html](dashboard/index.html) in a browser (starts in
labelled **DEMO** mode with in-browser simulated data — never presented as
live readings). For live data pick *Live MQTT*, set a `wss://` broker URL
(e.g. `wss://broker.hivemq.com:8884/mqtt`) and press Connect.

### 3 · Real hardware

```bash
cd firmware
pio run --build-flag 'WIFI_SSID="YourNet"' --build-flag 'WIFI_PASSWORD="..."' \
        --build-flag 'MQTT_BROKER_HOST="broker.hivemq.com"' \
        --build-flag 'OTA_PASSWORD="pick-a-strong-one"'
pio run -t upload
```

Credentials are compile-time flags only — none are committed. Optional
`-DRELAY_ACTIVE_LOW` for active-low relay modules. Details:
[firmware/README.md](firmware/README.md) · [docs/USER_MANUAL.md](docs/USER_MANUAL.md)

## 📡 MQTT API (summary)

Topics: `agrosense/agrosense-esp32/telemetry` · `/command` · `/event` · `/status` (retained).

```jsonc
// telemetry (every 5 s)
{"device":"agrosense-esp32","temperature":29.4,"humidity":65.8,"soilMoisture":42,
 "light":72,"pump":"ON","mode":"AUTO","threshold":35,"uptime":120,"dhtValid":true,"soilValid":true}
// commands (validated firmware-side: unknown/out-of-range are ignored)
{"cmd":"pump_on"}  {"cmd":"pump_off"}  {"cmd":"auto"}  {"cmd":"manual"}
{"cmd":"set_threshold","value":40}  {"cmd":"telemetry"}  {"cmd":"sleep"}
```

Full spec + mosquitto examples: [docs/api/mqtt-topics.md](docs/api/mqtt-topics.md)

## 🧵 FreeRTOS architecture

| Task | Core | Period | Job |
|---|---|---|---|
| SensorTask | 1 | 2 s | Sample + calibrate + filter sensors |
| IrrigationTask | 1 | 500 ms | Relay decisions; drains MQTT command queue |
| DisplayTask | 0 | 500 ms | Rotate OLED pages |
| NetworkTask | 0 | 1 s | WiFi state machine + OTA handle + status LED |
| MQTTTask | 0 | 200 ms | PubSubClient loop, reconnect, 5 s telemetry |

Tasks share mutex-protected snapshots; the MQTT callback only enqueues
validated commands. Local control never blocks on the network.

## 💧 Irrigation algorithm

AUTO: start when `soil < threshold` (default 35 %), stop at
`threshold + 8 %` hysteresis. Hard rules in **both** modes: stop at 60 s
max runtime → 30 s cooldown; invalid soil sample → immediate stop + lockout;
pump OFF at boot and before sleep. MANUAL changes state only via commands.

## 🔋 Deep sleep & 🔄 OTA

Long-press the button (1.5 s) or send `{"cmd":"sleep"}` → pump OFF, OLED
off, WiFi/BT off → deep sleep (ext0 button wake GPIO33 + 5 min RTC timer).
Boot logs print the wake cause. OTA uses ArduinoOTA over the dual
`ota_0/ota_1` partitions in `firmware/partitions.csv` (rollback-safe).

## 🖨️ PCB & enclosure

Complete, build-ready design package in [`hardware/`](hardware/bill-of-materials.csv):
schematic specification with net list, pin/connector tables, BOM, and a
parametric OpenSCAD enclosure (110×80×42 mm). KiCad/OpenSCAD were not
available in the build environment, so Gerbers/STLs are generated with the
documented one-liners rather than committed unverified — see
[hardware/pcb/kicad-project/README.md](hardware/pcb/kicad-project/README.md).

## ✅ Testing results

Firmware compiles clean with PlatformIO (RAM 17.5 %, Flash 83.2 % of the
1.25 MB OTA partition); dashboard JS passes `node --check`;
25/25 host logic tests (calibration, hysteresis, timeout, fault lockout,
payload schema) pass; project validator (JSON, links, Wokwi pin coverage,
credential hygiene) passes 22/22. Interactive Wokwi runs, KiCad/OpenSCAD
exports and physical hardware remain NOT EXECUTED — see the per-test truth table:
[FINAL_TEST_REPORT.md](FINAL_TEST_REPORT.md). Reproduce anytime:

```bash
python tests/firmware/test_logic.py
python tests/validate_project.py
cd firmware && pio run -t size
```

## ⚠️ Limitations & future work

- No physical hardware validation (accuracy, currents, relay behaviour).
- PCB/enclosure are specifications/sources, not fabricated parts; enclosure
  is not waterproof-tested; broker TLS is a future upgrade.
- Future: fab run + Gerbers, pump current sensing, rain/flow metering,
  solar/battery low-power variant, multi-node mesh, ET-based scheduling.

## 📚 Documentation

[Project report](docs/PROJECT_REPORT.md) ·
[User manual](docs/USER_MANUAL.md) ·
[Troubleshooting](docs/TROUBLESHOOTING.md) ·
[Architecture](docs/architecture/architecture.md) ·
[Deployment](docs/deployment/deployment.md) ·
[Testing guide](docs/testing/testing.md)

## 👤 Author

**Mogali Shyam** — GitHub: [github.com/shyam403](https://github.com/shyam403)

Week-4 major project · IoT & C Embedded Programming Internship.
Licensed under the MIT License — see [LICENSE](LICENSE).
