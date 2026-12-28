# Flowcharts

Rendered Mermaid versions of the main firmware flows (also embedded in
`docs/architecture/architecture.md`).

## Boot sequence

```mermaid
flowchart TD
    A[Power on / wake] --> B[Serial 115200]
    B --> C[PowerMgr init + reportWakeCause]
    C --> D[Irrigation init<br/>relay OFF first]
    D --> E[Sensors init + first sample]
    E --> F[OLED init]
    F --> G[WiFi STA begin]
    G --> H[MQTT service init]
    H --> I[OTA service init]
    I --> J[Start FreeRTOS tasks]
    J --> K[Autonomous irrigation]
```

## Sensor cycle (every 2 s)

```mermaid
flowchart LR
    A[8x analogRead averaged] --> B[Calibration ADC→%]
    B --> C[Moving average window x5]
    C --> D{DHT22 in range?}
    D -- Yes --> E[Update temp/humidity]
    D -- No --> F[Flag dhtValid=false<br/>keep last good values]
    E --> G[Publish snapshot under mutex]
    F --> G
```

## WiFi reconnect (non-blocking)

```mermaid
flowchart TD
    A[NetworkTask 1 s tick] --> B{WL_CONNECTED?}
    B -- Yes --> C[Update RSSI/IP state]
    B -- No --> D{5 s since last attempt?}
    D -- No --> E[Return immediately<br/>irrigation unaffected]
    D -- Yes --> F[disconnect + begin<br/>count reconnects]
    F --> E
```

## MQTT publish cycle (every 5 s)

```mermaid
flowchart TD
    A[MQTTTask 200 ms] --> B{WiFi up?}
    B -- No --> C[Disconnect MQTT, skip]
    B -- Yes --> D{Connected?}
    D -- No --> E[Retry connect max 1/3 s<br/>subscribe command topic]
    D -- Yes --> F[client.loop]
    F --> G{5 s elapsed or telemetry requested?}
    G -- Yes --> H[Publish telemetry JSON]
    G -- No --> I[Idle]
```
