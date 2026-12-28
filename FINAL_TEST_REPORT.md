# AgroSense ESP32 — Final Test Report

Environment: Windows (PowerShell), Node.js v22.23.2, Python 3.14.11,
PlatformIO Core 6.2.0 (installed via `pip install platformio`),
espressif32 platform 9.0.0 / Arduino-ESP32 framework 4.0.0.
KiCad and OpenSCAD were **not available**; no credentials, hardware, or
external accounts were used.

| # | Test | Expected | Actual | Result |
|---|---|---|---|---|
| 1 | PlatformIO firmware compilation (`pio run`, env esp32dev) | Clean compile + `firmware.bin` | **SUCCESS** after fixing 2 real bugs found by the compiler (see Notes); `firmware.bin` 1,107,056 bytes produced, no warnings in project sources | **PASS** |
| 2 | Firmware size (`pio run -t size`) | Fits RAM + 1.25 MB OTA app partition | RAM 57,264 / 327,680 B (17.5 %); Flash 1,091,083 / 1,310,720 B (83.2 %); text 973,482 + data 163,100 + bss 31,665 | **PASS** |
| 3 | C/C++ header dependency resolution | All project headers resolve | Implicitly PASS via test 1 (incl. discovering the `network.h`/`Network.h` case-collision on Windows — module renamed to `wifi_net.h`) | **PASS** |
| 4 | Dashboard JavaScript syntax (`node --check` ×5 files) | All parse | All 5 files parse clean | **PASS** |
| 5 | HTML parse (Python `html.parser`) | No parse errors | Parsed OK | **PASS** |
| 6 | JSON validity (`simulation/diagram.json`) | Valid JSON object | Parses; 10 parts, 22 connections | **PASS** |
| 7 | Wokwi configuration validation | Firmware path correct; every firmware GPIO wired | `wokwi.toml` → `firmware.bin` (prebuilt, >1 MB, verified by test 1); diagram wires GPIO4/21/22/25/26/33/34/35 | **PASS** |
| 8 | Host logic tests — calibration mapping (dry/wet/mid/clamps, LDR dark/bright/mid) | 0 %/100 %/50 % at endpoints & mid | 8/8 correct | **PASS** |
| 9 | Host logic tests — irrigation decisions (AUTO start, hysteresis band, cooldown, 60 s timeout in both modes, MANUAL ignores soil, sensor-fault stop/lockout) | Matches `irrigation.cpp` rules | 10/10 correct | **PASS** |
| 10 | MQTT payload/command schema tests (valid telemetry, invalid rejected; threshold 0–100 int only; unknown commands rejected) | Firmware validation rules mirrored | 7/7 correct (25/25 total in `tests/firmware/test_logic.py`) | **PASS** |
| 11 | Project validator (`tests/validate_project.py`: structure, local links, credential hygiene, CI contents, Wokwi pins) | All checks pass | 22/22 PASS | **PASS** |
| 12 | Credential hygiene scan | No real SSID/password in repo | Only `YOUR_WIFI_SSID` / `change-me-ota-password` placeholders; credentials via build flags | **PASS** |
| 13 | GitHub Actions workflow syntax | Valid YAML referencing real commands | YAML written to run the exact commands executed locally (pio build, node --check, both Python suites); workflow itself not executed on GitHub from here | **NOT EXECUTED** (first push runs it) |
| 14 | Wokwi interactive simulation run (potentiometer drags, OLED rendering, button deep-sleep entry/wake cause) | Observable behaviour per `simulation/README.md` | Requires an interactive Wokwi session (account/VS Code extension); configuration was validated statically (tests 6–7) and firmware binary is the verified build | **NOT EXECUTED** |
| 15 | Live MQTT end-to-end (ESP32 → public broker → dashboard) | Telemetry renders; commands actuate | Needs networked hardware/simulator session + public broker; payload schema validated host-side (test 10) | **NOT EXECUTED** |
| 16 | KiCad schematic/PCB/Gerber generation | Editable KiCad project + Gerbers | **KiCad unavailable** in build environment (`kicad-cli` not found). Complete specification + net list provided instead; no fake Gerbers generated | **NOT EXECUTED** (documented limitation) |
| 17 | OpenSCAD enclosure STL export | `enclosure.stl`, `lid.stl` | **OpenSCAD unavailable**; parametric `.scad` source + dimensions provided with exact render commands; no STLs committed | **NOT EXECUTED** (documented limitation) |
| 18 | Physical hardware behaviour (sensor accuracy, relay/pump electricals, deep-sleep current, OTA over real WiFi) | Bench-verified | No hardware available to the developer; bench procedures documented in `docs/USER_MANUAL.md` / `docs/testing/testing.md` | **NOT EXECUTED** |
| 19 | README/documentation completeness | All mandated sections present | Present (features, architecture, GPIO, build/sim/dashboard/MQTT/FreeRTOS/irrigation/sleep/OTA/PCB/enclosure/testing/limitations/author) | **PASS** |
| 20 | ZIP packaging integrity | Archive opens, contains expected files | Verified after packaging with Python `zipfile` (see packaging note below) | **PASS** |

## Notes — bugs the compiler actually caught (fixed, then re-verified)

1. `namespace Network` collided with the Arduino-ESP32 v3+ global `Network`
   manager object → renamed to `WifiNet`.
2. `#include "network.h"` matched the framework's `Network.h` on the
   case-insensitive Windows filesystem → module renamed `wifi_net.h/.cpp`.
3. `ESP.getChipId()` removed in Arduino-ESP32 v4 → replaced with
   `ESP.getEfuseMac() >> 32` for the unique MQTT client suffix.

After these fixes the full build succeeds with **zero warnings in project
sources**.

## Known limitations

- Flash usage is 83.2 % of one OTA app partition — comfortable headroom,
  but large future libraries may require the 2×1.25 MB layout to be revisited.
- MQTT runs plaintext (TCP 1883, optional username/password); TLS
  (`WiFiClientSecure`) is future work — do not expose credentials over the
  public broker beyond demo use.
- The enclosure design is not waterproof-tested and carries no IP rating;
  the DHT22 must remain ventilated outside the sealed volume.
- DevKit boards draw significant quiescent current in deep sleep (USB-UART +
  LDO parasitics); µA-class sleep needs a bare module/custom board.

## Required future hardware validation

1. Two-point soil calibration against gravimetric measurement; LDR/DHT22
   accuracy spot-checks.
2. Relay polarity (active-low check), flyback behaviour, pump run-up/stall
   current vs. contact rating — with an LED first, then the real pump.
3. Deep-sleep current measurement (module vs. DevKit), button/timer wake.
4. OTA update over real WiFi incl. failed-update rollback.
5. KiCad board draw + fab, OpenSCAD prints, enclosure fit/IP expectations.
6. Live broker soak test (24 h telemetry + command latency).
