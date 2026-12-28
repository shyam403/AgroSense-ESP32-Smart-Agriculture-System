# Circuit Diagrams

- `agrosense-schematic.svg` — readable block/wiring schematic of the whole
  system (power, sensors, OLED, relay driver, pump supply separation).
- Full net-list level detail (labels, footprints, safety notes) lives in
  `hardware/pcb/schematic/schematic-specification.md`; the pin/connector
  tables are in `hardware/pcb/pin-mapping.csv` and
  `hardware/pcb/connector-table.md`.
- The interactive, wire-for-wire version is `simulation/diagram.json`
  (open it in Wokwi to see every connection).

Safety invariant shown in every diagram: the **pump is powered from its own
external supply through the relay contacts**; the ESP32 only drives the
relay coil via a transistor. No GPIO ever powers a pump directly.
