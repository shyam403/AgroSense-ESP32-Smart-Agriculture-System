# Wokwi Simulation

Virtual hardware used (no physical board required):

| Firmware need | Wokwi part | Notes |
|---|---|---|
| ESP32 DevKit V1 | `board-esp32-devkit-v1` | matches `env:esp32dev` |
| DHT22 | `wokwi-dht22` | click to edit temperature / humidity |
| SSD1306 OLED | `wokwi-ssd1306` | I2C on GPIO21/22, 0x3C |
| Capacitive soil probe | `wokwi-potentiometer` (slider) | **substitute**: SIG -> GPIO34. Drag to change moisture. |
| LDR | `wokwi-potentiometer` (slider) | **substitute**: SIG -> GPIO35. Drag to change light. |
| Relay + pump | `wokwi-led` (red) + 220 Ω resistor | **substitute**: lights when GPIO26 drives the relay. Real relay modules are usually active-low; the sim LED is active-high (RELAY_ACTIVE_LOW off). |
| Status LED | `wokwi-led` (green) + 220 Ω | GPIO25, blinks without WiFi in sim |
| Wake button | `wokwi-pushbutton` | GPIO33 to GND (INPUT_PULLUP). Long-press >1.5 s = deep sleep request; press again / wait for timer to wake. |

## Run it

1. A prebuilt `firmware.bin` (PlatformIO `env:esp32dev`, verified compile) is included so you can simulate immediately. To rebuild: `cd ../firmware && pio run` then copy `.pio/build/esp32dev/firmware.bin` over `./firmware.bin`.
2. Open this `simulation/` folder in VS Code with the **Wokwi** extension and press *Start Simulation*, or import at <https://wokwi.com> (New project → ESP32, replace diagram, set firmware path per `wokwi.toml`).
3. Watch the Serial Monitor and the OLED pages rotate every 0.5 s.

## Try irrigation

- Drag the **soil potentiometer** down so reported moisture falls below 35 % → pump LED turns on in AUTO mode.
- Raise moisture above 43 % (threshold + hysteresis) → pump stops.
- Leave moisture low for >60 s → safety timeout stops the pump, then a 30 s cooldown applies.
- Click the DHT22 to change temperature/humidity; the OLED and serial log update every 2 s.
- Hold the red button >1.5 s → device enters deep sleep (pump off, OLED off). Press again or wait 5 min for the timer wake-up; the boot log prints the wake cause.

WiFi/MQTT remain offline in Wokwi by default (placeholder SSID); local irrigation works regardless — that autonomy is intentional (see `docs/architecture/architecture.md`).
