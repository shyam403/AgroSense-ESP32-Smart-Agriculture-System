# AgroSense User Manual

## Quick start (simulation, no hardware)

1. Build firmware: `cd firmware && pio run`
2. Start the Wokwi simulation (see `simulation/README.md`).
3. Drag the soil slider down until moisture < 35 % → pump LED lights (AUTO).
4. Open `dashboard/index.html` in a browser — it starts in labelled DEMO mode.

## Quick start (real ESP32)

1. Wire per `hardware/pcb/pin-mapping.csv` (DevKit jumpers are fine to start).
   Power the soil probe from **3V3**. Never drive a pump from a GPIO — use the
   relay circuit in `docs/circuit-diagrams/agrosense-schematic.svg`.
2. Build with your credentials:
   `pio run --build-flag 'WIFI_SSID="..."' --build-flag 'WIFI_PASSWORD="..."'`
3. `pio run -t upload`, open the serial monitor at 115200 baud.
4. OLED pages rotate: sensors → pump → network → status.

## Operating modes

- **AUTO** (default): pump starts below the threshold (default 35 %), stops
  at threshold + 8 %. Max 60 s per run, 30 s cooldown.
- **MANUAL**: pump changes only from dashboard/MQTT commands. The 60 s safety
  timeout and sensor-fault lockout still apply.

## Dashboard controls

- Mode buttons switch AUTO/MANUAL; Pump ON/OFF act immediately (validated).
- Threshold slider (5–80 %) + Apply sends `set_threshold`.
- Theme button toggles dark mode (remembered).
- Live mode: set a `wss://` broker URL + topics, press Connect.

## Deep sleep

Hold the wake button >1.5 s (or send `{"cmd":"sleep"}`): pump stops, OLED
goes dark, device sleeps. Press the button again or wait 5 minutes to wake;
the serial log prints the wake cause.

## OTA updates

After the first USB flash, update over WiFi with
`pio run -t upload` (espota to `agrosense-esp32.local`, password = your
`OTA_PASSWORD` build flag). Watch progress in the serial monitor.

## Sensor calibration (2-minute procedure)

1. Read the soil % with the probe in dry soil/air → note it.
2. Dip the probe in water → note that %.
3. Adjust `SOIL_ADC_DRY/WET` in `firmware/include/config.h` (or trust the
   defaults for a first run) and rebuild. LDR: cover/uncover similarly for
   `LDR_ADC_DARK/BRIGHT`.
