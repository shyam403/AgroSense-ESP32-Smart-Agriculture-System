# AgroSense ESP32 — Project Report

**Author:** Mogali Shyam · **GitHub:** <https://github.com/shyam403> ·
**Firmware:** v1.0.0 · **Repository:** `AgroSense-ESP32-Smart-Agriculture-System`

## 1. Problem & objectives

Manual irrigation wastes water (over-watering fixed schedules) and misses
dry spells. AgroSense measures the variables that actually decide irrigation
— soil moisture first, with temperature, humidity and light as context —
and waters only when needed, while remaining fully functional locally when
the network is down.

Objectives: (1) reliable multi-sensor monitoring, (2) safe automatic pump
control with hard timeouts, (3) local OLED feedback, (4) MQTT telemetry +
remote control, (5) battery-friendly deep sleep, (6) OTA updates,
(7) everything demonstrable without physical hardware via Wokwi.

## 2. System overview

ESP32 reads a capacitive soil probe (GPIO34), an LDR divider (GPIO35) and a
DHT22 (GPIO4), filters and calibrates the values, and drives a relay
(GPIO26) from the IrrigationTask. Five FreeRTOS tasks (sensor, irrigation,
display, network, MQTT) share mutex-protected snapshots; MQTT commands are
validated and queued, never executed in the callback. See
`docs/architecture/architecture.md` for diagrams.

## 3. Key design decisions

- **ADC1 pins 34/35 for analog inputs.** ESP32 ADC2 pins are unusable with
  WiFi on; ADC1 input-only pins avoid that classic trap.
- **Pump OFF before everything** at boot and before deep sleep; sensor fault
  locks the pump out at any moment.
- **Hysteresis (8 %) + 60 s max run + 30 s cooldown** — three independent
  guards against relay chatter, dry-running pumps and watering a stuck sensor.
- **Autonomy over connectivity.** WiFi/MQTT failures degrade to local-only
  operation; irrigation logic has no network dependency.
- **Simulation-first.** Potentiometers stand in for soil/light analog
  voltages and an LED for the relay/pump in Wokwi, with the mapping
  documented rather than disguised.

## 4. Power management

Normal mode keeps WiFi associated (tens of mA class). Deep sleep (long-press
button or `{"cmd":"sleep"}`) stops the pump, blanks the OLED, powers down
WiFi/BT and sleeps with ext0 (GPIO33 button) + 5-minute RTC timer wake-ups.
On a bare ESP32 module deep-sleep current is in the µA range; on a DevKit
board the USB-UART bridge and LDO quiescent current dominate real-world
draw — hardware measurement is listed as future validation in
`FINAL_TEST_REPORT.md`.

## 5. Firmware structure

Modular C++ (`firmware/src`, `firmware/include`), PlatformIO Arduino build:
sensors, calibration (pure functions), irrigation, display, network,
mqtt_service, ota_service, power_manager, task_manager, logger + `models.h`
shared types and `config.h` central configuration. Dual OTA partitions
(`partitions.csv`, 4 MB flash layout: app0/app1 1.25 MB each).

## 6. Hardware design status

- Complete schematic specification + net list, pin mapping, connector table
  and priced-less BOM (`hardware/`). KiCad was not available in the build
  environment, so **no Gerbers are included** — the spec is written so the
  board can be drawn directly (checklist included).
- Parametric OpenSCAD enclosure (110×80×42 mm, OLED window, vents, cable
  entries, bosses). STLs are generated locally with one command; the design
  is **not** claimed waterproof-tested.

## 7. Dashboard

Responsive HTML/CSS/JS dashboard with live charts, controls, event log and
theme persistence. It has two honest modes: a clearly-labelled browser
simulator (demo) and a real MQTT-over-WebSocket client (live) that validates
every payload before rendering.

## 8. Testing summary

PlatformIO firmware compilation, JavaScript syntax checks, JSON/diagram
validation, host-side logic tests for calibration/irrigation thresholds and
project-structure/link checks were executed in the build environment; exact
per-test PASS/FAIL/NOT EXECUTED results are in `FINAL_TEST_REPORT.md`.
Wokwi runtime behaviour (button press, potentiometer values, OLED rendering)
can only be confirmed interactively in Wokwi and is documented as such.

## 9. Limitations

No physical hardware was available: sensor accuracy, relay/pump electrical
behaviour, real deep-sleep current, PCB fabrication and enclosure printing
remain future hardware validation. Public-broker MQTT is rate-limited and
unauthenticated — fine for demos, not production.

## 10. Future work

KiCad board + Gerbers and a fab run; current-sense pump supervision;
rain/flow metering; LoRaWAN/Solar + battery node variant; TLS MQTT with
per-device credentials; multi-node mesh with one gateway; ML-based
evapotranspiration scheduling using the weather inputs already collected.

## 11. Author

**Mogali Shyam** — <https://github.com/shyam403>
Week-4 major project, IoT & C Embedded Programming Internship.
