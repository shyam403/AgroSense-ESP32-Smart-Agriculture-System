# Connector Table

| Ref | Connector | Pins | Signal order | Mates with |
|---|---|---|---|---|
| J-SOIL | JST-XH 3P or header | 3 | 3V3 / AO / GND | Capacitive soil probe cable |
| J-DHT | JST-XH 3P or header | 3 | 3V3 / DATA / GND | DHT22 (AM2302) |
| J-OLED | 1×4 header 2.54 mm | 4 | 3V3 / GND / SCL / SDA | SSD1306 I2C module |
| J-LDR | 1×2 header | 2 | 3V3 / AO to GPIO35 tap | Raw LDR (divider on PCB) |
| J1 | DC barrel jack 5.5×2.1 mm | 2 | +5V / GND | 5 V adapter (≥2 A recommended) |
| TB1 | Screw terminal 2P 5.08 mm | 2 | COM / NO | Pump positive feed |
| TB2 | Screw terminal 2P 5.08 mm | 2 | Pump supply + / − | External pump power supply |
| SW1 | Tactile pushbutton footprint | 2 | GPIO33 / GND | Wake/sleep button |

Cable entries in the enclosure are on the bottom/side walls (see
`hardware/enclosure/dimensions.md`) so drips fall away from the PCB.
