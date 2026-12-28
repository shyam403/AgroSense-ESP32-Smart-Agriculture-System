# MQTT API

Broker-agnostic (PubSubClient on ESP32, MQTT.js in the dashboard).
Default public test broker: `broker.hivemq.com:1883` (TCP, firmware) /
`wss://broker.hivemq.com:8884/mqtt` (WebSocket, dashboard).
Override with build flags — see `firmware/README.md`.

## Topics

| Topic | Direction | QoS | Retained | Payload |
|---|---|---|---|---|
| `agrosense/agrosense-esp32/telemetry` | ESP32 → clients | 0 | no | Telemetry JSON (below), every 5 s |
| `agrosense/agrosense-esp32/command` | clients → ESP32 | 1 | no | Command JSON (below) |
| `agrosense/agrosense-esp32/event` | ESP32 → clients | 0 | no | Event JSON (pump/sleep/OTA notices) |
| `agrosense/agrosense-esp32/status` | ESP32 → clients | 0 | **yes** | `{"device":"agrosense-esp32","online":true,"fw":"1.0.0"}`; LWT publishes `online:false` on ungraceful disconnect |

## Telemetry payload

```json
{
  "device": "agrosense-esp32",
  "temperature": 29.4,
  "humidity": 65.8,
  "soilMoisture": 42,
  "light": 72,
  "pump": "ON",
  "mode": "AUTO",
  "threshold": 35,
  "uptime": 120,
  "dhtValid": true,
  "soilValid": true
}
```

`uptime` is seconds since boot. Invalid DHT22 reads report `0.0` with
`dhtValid:false` so dashboards can grey the values out instead of trusting them.

## Commands (all validated firmware-side before acting)

```json
{"cmd":"pump_on"}                        MANUAL pump start (rejected if sensor fault)
{"cmd":"pump_off"}                       Pump stop
{"cmd":"auto"}                           Switch to AUTO mode
{"cmd":"manual"}                         Switch to MANUAL mode
{"cmd":"set_threshold","value":40}       New threshold, integer 0..100 only
{"cmd":"telemetry"}                      Force an immediate telemetry publish
{"cmd":"sleep"}                          Safe deep-sleep entry
```

Unknown commands, malformed JSON, and out-of-range thresholds are logged and
ignored (never actuated). Commands are queued (`CommandMsg`) and executed by
IrrigationTask, which re-checks every safety rule.

## Quick test with mosquitto

```bash
mosquitto_sub -h broker.hivemq.com -t 'agrosense/agrosense-esp32/#' -v
mosquitto_pub -h broker.hivemq.com -t 'agrosense/agrosense-esp32/command' \
  -m '{"cmd":"set_threshold","value":40}'
```
