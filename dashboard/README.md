# AgroSense Dashboard

Static HTML/CSS/JS dashboard (Chart.js + MQTT.js via CDN). No build step.

## Run

Open `index.html` directly in a browser, or serve the folder:

```bash
cd dashboard
python -m http.server 8000   # then visit http://localhost:8000
```

## Modes

- **Demo (default)** — clearly labelled `DEMO — simulated data` in the header.
  A browser-side simulator (`js/mock-data.js`) generates temperature, humidity,
  soil moisture, light and pump behaviour. Nothing shown in demo mode is real
  hardware data.
- **Live MQTT** — pick this in the Connection panel, set a WebSocket broker
  URL (e.g. `wss://broker.hivemq.com:8884/mqtt`), press **Connect**. Incoming
  telemetry is schema-validated; commands are published to the command topic
  as the JSON the firmware expects.

## Features

Sensor cards (soil, temperature, humidity, light, pump, link/device), AUTO/
MANUAL + pump + threshold controls, live charts, pump-state chart, recent
readings table, event log, dark/light theme, localStorage preferences,
responsive layout.

## Validation

```bash
node --check js/app.js && node --check js/mock-data.js && \
node --check js/charts.js && node --check js/mqtt-client.js && node --check js/controls.js
```
