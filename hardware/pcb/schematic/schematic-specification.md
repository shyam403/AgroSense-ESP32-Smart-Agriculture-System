# AgroSense PCB — Schematic Design Specification

> Status: **complete design specification**. KiCad was not available in the
> build environment, so no `.kicad_sch` / Gerber files are claimed or included.
> Everything needed to draw the schematic in KiCad 7/8 in one sitting is below.

## Circuit blocks

1. **Power input** — 5 V DC jack J1 → PTC fuse F1 → main 5 V rail. AMS1117-3.3
   (or the DevKit's onboard regulator if using a socketed DevKit carrier)
   produces the 3.3 V rail for ESP32, DHT22, OLED and soil probe.
   Bulk 100 µF + 100 nF decoupling at the regulator output **and** at the
   relay coil supply.
2. **ESP32** — ESP32-WROOM-32 module footprint (or two 15-pin 2.54 mm headers
   accepting a DevKit V1). EN/RESET with 10 k pull-up + 1 µF to GND, GPIO0
   boot button header.
3. **Soil moisture** — 3-pin header J-SOIL (3V3 / AO / GND), AO → GPIO34.
   Power the probe from 3V3 so its analog output can never exceed the ADC
   range (many modules output up to VCC).
4. **DHT22** — 3-pin header J-DHT (3V3 / DATA / GND), DATA → GPIO4 with a
   10 kΩ pull-up to 3V3 (R3). Optional 100 nF across its supply pins.
5. **LDR divider** — raw LDR + R4 10 kΩ divider from 3V3, tap → GPIO35.
   Bright light lowers the tap voltage (inverted), matching firmware calibration.
6. **OLED** — 4-pin header J-OLED (3V3 / GND / SCL / SDA), GPIO22/21, 4.7 kΩ
   I2C pull-ups (many modules include them; include footprints anyway).
7. **Relay driver** — GPIO26 → R5 1 kΩ → base/gate of Q1 (2N7000 MOSFET or
   S8050 NPN). Relay coil between +5 V and Q1 drain/collector; flyback diode
   D1 (1N4007/SS14) across the coil, cathode to +5 V. Relay contacts:
   COM → pump-supply +, NO → pump + terminal TB1. **The pump is powered from
   the external supply on TB2 through the relay contacts — never from ESP32.**
   Choose driver polarity for your relay module (active-low modules energise
   with GPIO LOW; set `RELAY_ACTIVE_LOW` build flag accordingly).
8. **Status LEDs** — GPIO26 path LED1 (red, pump) via R1 220 Ω; GPIO25 LED2
   (green, WiFi) via R2 220 Ω, cathodes to GND.
9. **Wake button** — SW1 from GPIO33 to GND, 100 nF debounce to GND optional,
   firmware uses INPUT_PULLUP + long-press timing.
10. **Mounting** — 4× M3 holes near corners, keep-out under the ESP32 antenna
    area (no copper pour within 5 mm of the module antenna edge).

## Net list (KiCad labels to use)

| Label | Connects |
|---|---|
| `+5V` | J1 in (after F1), relay coil +, LDO input |
| `+3V3` | LDO out, ESP32 3V3, DHT22 VCC, OLED VCC, soil VCC, LDR divider top |
| `SOIL_AO` | J-SOIL AO → ESP32 GPIO34 |
| `LDR_AO` | divider tap → ESP32 GPIO35 |
| `DHT_DATA` | J-DHT DATA → GPIO4, R3 to +3V3 |
| `OLED_SCL` | GPIO22 → J-OLED SCL |
| `OLED_SDA` | GPIO21 → J-OLED SDA |
| `RELAY_DRV` | GPIO26 → R5 → Q1 |
| `WAKE_BTN` | GPIO33 → SW1 → GND |
| `STATUS_LED` | GPIO25 → R2 → LED2 anode |
| `GND` | single ground plane, star-connected at the power input |

## Safety & layout notes

- Relay-coil current (typ. 70–90 mA @5 V) must not flow through the ESP32
  board's thin traces: route the coil/pump power pours wide (≥0.8 mm) and keep
  them away from the analog inputs (GPIO34/35) to avoid ADC noise when the
  relay switches.
- Keep ≥6 mm creepage between mains-side pump terminals and logic ground if
  the external pump supply is mains-derived; the pump supply itself must be a
  certified enclosed adapter.
- Add a silkscreen legend mapping every header pin (SOIL, DHT, OLED) — field
  wiring errors are the #1 cause of "dead sensor" reports.
- ADC inputs: add optional 100 nF to GND at SOIL_AO/LDR_AO footprints for
  noise filtering; firmware also averages 8 samples + moving average.

## KiCad implementation checklist

- [ ] New project `AgroSense` (KiCad 7 or 8), 2-layer board 100×70 mm
- [ ] Place ESP32-WROOM-32 (or DevKit headers), wire per net list above
- [ ] ERC clean, assign footprints from BOM, annotate
- [ ] Route: power pours first, then analog, then I2C/digital
- [ ] DRC clean, add mounting holes + silkscreen labels
- [ ] Export Gerbers (`*-F_Cu.gtl`, `*-B_Cu.gbl`, mask, paste, silk, drill)
      and archive them under `hardware/pcb/kicad-project/`

See `../pin-mapping.csv` and `../connector-table.md`.
