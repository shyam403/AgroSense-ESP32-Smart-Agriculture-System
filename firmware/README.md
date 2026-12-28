# AgroSense Firmware

ESP32 firmware (PlatformIO + Arduino framework), modular C++ with FreeRTOS tasks.

## Build

```bash
cd firmware
pio run                                   # uses placeholder credentials, compiles clean
pio run -t size                           # RAM/Flash report
```

Compile-time credentials (never commit real secrets):

```bash
pio run \
  --build-flag 'WIFI_SSID="MyHomeNet"' \
  --build-flag 'WIFI_PASSWORD="mysecret"' \
  --build-flag 'MQTT_BROKER_HOST="broker.hivemq.com"' \
  --build-flag 'OTA_PASSWORD="pick-a-strong-one"'
```

Optional: `-DRELAY_ACTIVE_LOW` for the common active-low relay modules.

## Upload

- USB: `pio run -t upload`
- OTA (same network, hostname `agrosense-esp32`): uncomment the `upload_protocol/port`
  lines in `platformio.ini`, then `pio run -t upload`. The dual `ota_0/ota_1`
  partition layout in `partitions.csv` means a bad update rolls back safely.

## Modules

| File | Role |
|---|---|
| `src/main.cpp` | Boot order (relay OFF first), then start tasks |
| `src/sensors.cpp` | ADC averaging, DHT22, validation, moving average |
| `src/calibration.cpp` | ADC→% mapping (pure, host-testable) |
| `src/irrigation.cpp` | AUTO/MANUAL, hysteresis, 60 s timeout, 30 s cooldown, fault lockout |
| `src/display.cpp` | SSD1306, 4 rotating pages |
| `src/wifi_net.cpp` | Non-blocking WiFi reconnect state machine (named to avoid clashing with the framework's `Network.h`/global `Network` object) |
| `src/mqtt_service.cpp` | Telemetry JSON publish, validated command queue |
| `src/ota_service.cpp` | ArduinoOTA with progress/error logging |
| `src/power_manager.cpp` | ext0 + timer deep sleep, wake-cause reporting |
| `src/task_manager.cpp` | FreeRTOS tasks pinned to cores |
| `src/logger.cpp` | `[ms][LEVEL][TAG]` serial logging |

## Calibration

Defaults assume a capacitive probe: dry ≈ 3200 ADC counts, saturated ≈ 1200.
Edit `SOIL_ADC_DRY/SOIL_ADC_WET` in `include/config.h` after a two-point
(bucket of dry soil / cup of water) calibration. `LDR_ADC_DARK/BRIGHT` likewise.

## Safety behaviour (all modes)

1. Pump OFF at boot before any other peripheral starts.
2. Invalid soil reading → pump locked OFF (including mid-cycle).
3. Maximum continuous run 60 s, then 30 s forced cooldown.
4. AUTO hysteresis 8 % prevents relay chatter.
5. Deep sleep always stops the pump and blanks the OLED first.
