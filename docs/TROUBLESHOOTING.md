# Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| OLED blank, serial alive | I2C address/wiring | Check SDA=GPIO21, SCL=GPIO22, addr 0x3C; firmware continues headless by design |
| Soil always 0 % or 100 % | Probe powered from 5 V (AO > 3.3 V) or dry/wet constants far off | Power probe from 3V3; recalibrate per USER_MANUAL |
| Soil % inverted | Wet/dry constants swapped for your module | Ensure `SOIL_ADC_WET < SOIL_ADC_DRY` for capacitive probes |
| DHT22 shows ERR | Data pin ≠ GPIO4, missing 10 kΩ pull-up, or read too fast | DHT22 needs ≥2 s between reads (firmware does 2 s); check pull-up to 3V3 |
| Pump never starts in AUTO | Soil ≥ threshold, cooldown active, or sensor fault | Lower threshold / raise moisture range in sim; check serial `IRRIGATION` logs |
| Pump stops after ~60 s | Safety max-runtime (by design) | Normal. Raise moisture or convert problem is threshold placement |
| Relay LED opposite of expected | Active-low module | Rebuild with `-DRELAY_ACTIVE_LOW` (real hardware); Wokwi LED is active-high |
| WiFi never connects in Wokwi | Placeholder SSID compiled in | Expected in sim. Local irrigation/OLED still work; pass real flags for hardware |
| MQTT offline but WiFi OK | Broker host/port or WS vs TCP mismatch | Firmware: TCP 1883 `broker.hivemq.com`; dashboard live mode needs `wss://` URL |
| Dashboard charts empty in live mode | Wrong topic or CDN blocked | Confirm telemetry topic string; check Event Log; demo mode works offline except CDN charts |
| Deep sleep won't wake on button | Button not on GPIO33 or ext0 config lost | GPIO33 is RTC-capable; firmware configures ext0 at sleep entry |
| OTA upload fails | mDNS/hostname mismatch or wrong password | Use the IP if `.local` fails; password must match `OTA_PASSWORD` build flag |
| `pio run` fails on library download | Network/proxy | Retry; libraries are pinned in `platformio.ini` lib_deps |

Serial log tags to grep: `BOOT`, `SENSORS`, `IRRIGATION`, `NETWORK`, `MQTT`,
`DISPLAY`, `OTA`, `POWER`, `TASKS`.
