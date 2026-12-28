# Enclosure Dimensions & Design Notes

Parametric source: `openscad/agrosense_enclosure.scad`
(render with `openscad -o ../stl/enclosure.stl agrosense_enclosure.scad`;
STL files are **not** committed because OpenSCAD was unavailable in the
build environment — render them locally from the source).

| Parameter | Value | Notes |
|---|---|---|
| Outer box | 110 × 80 × 42 mm | fits the 100×70 mm PCB spec + cable bend radius |
| Wall thickness | 2.4 mm | 3 perimeters at 0.4 mm nozzle ≈ 1.2 mm… use ≥2.4 mm slicer walls for stiffness |
| Lid thickness | 3.0 mm | removable, 4× M3 screws into corner bosses |
| OLED window | 27 × 13 mm | for 0.96" SSD1306 module (module PCB ≈ 25×23 mm behind window) |
| LDR aperture | Ø8 mm | align with on-board LDR; add translucent diffuser if desired |
| PCB bosses | Ø6 mm, 12 mm tall, M3 pilot Ø3.2 mm | 4× corners at 6 mm inset |
| Cable entries | 3× slots 14×12 mm on −Y wall | soil probe, DHT22, pump/power cables; fit rubber grommets |
| Ventilation | 6 slots on +X wall, 8 slots in lid | keeps the ESP32 WiFi module cool; not suitable for rain-exposed mounting without a drip shield |
| Suggested material | PETG or ASA | ASA for outdoor UV; PLA is indoor/demo only |

## Water-resistance intent (not tested)

- Mount with cable entries facing **down**, lid screws torqued evenly,
  a closed-cell foam/adhesive gasket in the lid lip groove, and silicone
  sealant around cable grommets for sheltered-outdoor use.
- This design has **not** been pressure/water tested and carries no IP
  rating. The soil probe and DHT22 must live outside the box on cables;
  the DHT22 in particular needs airflow and must not be sealed inside.

## PCB keep-out reminders

- ESP32 antenna end must not sit under metal or against the lid; keep ≥5 mm
  clearance from the box wall on the antenna side.
- Relay and terminal block stand ~15–20 mm tall — bosses set the PCB
  12 mm above the floor; verify total stack < 42 mm box height.
