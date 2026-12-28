# Deployment Guide

## Firmware

```bash
cd firmware
pio run -t size        # check RAM/Flash headroom
pio run \
  --build-flag 'WIFI_SSID="FieldNet"' \
  --build-flag 'WIFI_PASSWORD="..."' \
  --build-flag 'MQTT_BROKER_HOST="mqtt.your-domain.example"' \
  --build-flag 'OTA_PASSWORD="a-long-random-password"' \
  -t upload            # USB first time; OTA afterwards
```

## Broker options

- Public test: HiveMQ `broker.hivemq.com` (TCP 1883 firmware / WSS 8884 dashboard).
- Self-hosted: Mosquitto/Eclipse Temurin MQTT or EMQX with TLS + per-device
  users for anything beyond a demo. The firmware builds with
  `MQTT_USERNAME/MQTT_PASSWORD` flags; TLS (`WiFiClientSecure`) is a
  documented future upgrade (see FINAL_TEST_REPORT limitations).

## Dashboard hosting

Serve the `dashboard/` folder from any static host (GitHub Pages works:
publish the repo root, set Pages source to `/dashboard` is not possible —
publish a branch/folder containing the dashboard, or copy it into `docs/`).
The page needs internet access for Chart.js/MQTT.js CDNs; all telemetry
handling degrades gracefully offline except live charts.

## Hardware deployment notes

- Mount the enclosure cable-entries-down, soil probe fully buried to its
  marked depth, DHT22 shaded but ventilated and ≥30 cm above soil splash.
- Pump supply: certified adapter only, fused, relay contacts rated above
  pump stall current. Keep pump wiring away from analog sensor cables.
- First-week checklist: verify OLED values vs. a handheld meter, confirm
  AUTO start/stop thresholds, pull the plug test (pump must fail safe OFF).
