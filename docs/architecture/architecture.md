# AgroSense System Architecture

## 1. High-level architecture

```mermaid
flowchart TB
    subgraph FIELD["Field layer"]
        SOIL[Capacitive soil probe]
        DHT[DHT22 temp/humidity]
        LDR[LDR light divider]
    end
    subgraph ESP32["ESP32 firmware (PlatformIO / Arduino)"]
        HAL[Hardware abstraction<br/>sensors.cpp · display.cpp]
        CAL[Calibration + filtering]
        IRR[Irrigation controller<br/>hysteresis · timeout · cooldown]
        PM[Power manager<br/>deep sleep / wake]
        NET[WiFi manager]
        MQTTP[MQTT service]
        OTA[OTA service]
        RTOS[FreeRTOS tasks]
    end
    subgraph CLOUD["Cloud / user"]
        BROKER[MQTT broker<br/>e.g. HiveMQ public]
        DASH[Browser dashboard]
        PHONE[Phone / laptop MQTT client]
    end
    SOIL --> HAL --> CAL --> IRR --> RELAY[Relay driver] --> PUMP[Water pump]
    DHT --> HAL
    LDR --> HAL
    HAL --> OLED[SSD1306 OLED]
    RTOS --> HAL & IRR & PM & NET & MQTTP & OTA
    NET --> BROKER
    MQTTP -->|telemetry JSON| BROKER
    BROKER -->|command JSON| MQTTP --> IRR
    OTA -->|firmware image| ESP32
    BROKER --> DASH
    DASH -->|commands| BROKER
    PHONE --> BROKER
```

Layer responsibilities:

| Layer | Implementation | Responsibility |
|---|---|---|
| Sensor | `firmware/src/sensors.cpp` | ADC sampling/averaging, DHT22 reads, validation |
| Calibration | `calibration.cpp` | ADC→% mapping, clamping |
| Hardware abstraction | module `init()` functions | pin setup, peripheral begin, safe boot states |
| Irrigation control | `irrigation.cpp` | AUTO/MANUAL logic, hysteresis, safety timeouts |
| Communication | `wifi_net.cpp`, `mqtt_service.cpp` | WiFi reconnect state machine, MQTT pub/sub |
| Power | `power_manager.cpp` | deep sleep entry, wake-cause reporting |
| OTA | `ota_service.cpp` + `partitions.csv` | ArduinoOTA, dual-app partitions |
| FreeRTOS | `task_manager.cpp` | pinned tasks, mutex snapshots, command queue |
| Dashboard | `dashboard/` | demo simulator + optional live MQTT.js client |

Design rule: **local irrigation never depends on the network.** SensorTask and
IrrigationTask keep working with WiFi/MQTT completely down.

## 2. Hardware connections (summary)

Full table in `hardware/pcb/pin-mapping.csv`. GPIO34 (soil) and GPIO35 (LDR)
are ADC1 input-only pins, safe with WiFi. DHT22 on GPIO4. Relay driver on
GPIO26. OLED I2C GPIO21/22. Wake button GPIO33 (RTC-capable, ext0 wake).
Status LED GPIO25.

## 3. Data flow

```mermaid
sequenceDiagram
    participant S as SensorTask (2s)
    participant SM as Sensor snapshot (mutex)
    participant I as IrrigationTask (500ms)
    participant D as DisplayTask (500ms)
    participant M as MQTTTask (5s publish)
    participant B as Broker / Dashboard
    S->>SM: averaged, calibrated, validated sample
    I->>SM: read soil %
    I->>I: hysteresis + safety checks
    I-->>D: pump state via Irrigation snapshot
    D->>D: rotate OLED page
    M->>SM: telemetry snapshot
    M->>B: {temperature, humidity, soilMoisture, light, pump, mode, uptime}
    B-->>M: {"cmd":"pump_on"} / {"cmd":"set_threshold","value":40}
    M->>I: CommandMsg via FreeRTOS queue
    I->>I: validate (mode, sensor fault, timeout)
```

## 4. FreeRTOS task interaction

```mermaid
flowchart LR
    subgraph CORE1["Core 1"]
        ST[SensorTask pri 3<br/>2 s]
        IT[IrrigationTask pri 3<br/>500 ms]
    end
    subgraph CORE0["Core 0"]
        DT[DisplayTask pri 2<br/>500 ms rotation]
        NT[NetworkTask pri 2<br/>1 s + OTA handle]
        MT[MQTTTask pri 2<br/>200 ms loop, 5 s publish]
    end
    ST -->|mutex snapshot| SM[(SensorData)]
    SM --> IT & DT & MT
    MT -->|queue| IT
    IT -->|mutex snapshot| IS[(IrrigationState)]
    IS --> DT & MT
    NT -->|NetworkState| DT
    IT -.->|long-press / sleep cmd| PM[PowerMgr<br/>esp_deep_sleep]
```

## 5. Irrigation decision flowchart

```mermaid
flowchart TD
    A[Tick 500 ms] --> B{Soil sample valid?}
    B -- No --> C{Pump ON?}
    C -- Yes --> D[STOP pump<br/>reason: sensor-failure]
    C -- No --> E[Lock out start]
    B -- Yes --> F{Run time ≥ 60 s?}
    F -- Yes --> G[STOP pump<br/>reason: max-runtime]
    F -- No --> H{Mode?}
    H -- MANUAL --> I[Only MQTT/local commands change pump]
    H -- AUTO --> J{Pump ON?}
    J -- Yes --> K{Soil ≥ threshold + 8%?}
    K -- Yes --> L[STOP pump<br/>target reached]
    K -- No --> M[Keep watering]
    J -- No --> N{Cooldown 30 s elapsed?}
    N -- Yes --> O{Soil < threshold?}
    O -- Yes --> P[START pump]
    O -- No --> M
    N -- No --> M
```

## 6. Deep sleep flowchart

```mermaid
flowchart TD
    A[Long-press button 1.5 s<br/>or MQTT sleep command] --> B[EmergencyStop relay OFF]
    B --> C[OLED display OFF]
    C --> D[WiFi off + BT stop]
    D --> E[Configure ext0 wake GPIO33<br/>+ RTC timer 5 min]
    E --> F[esp_deep_sleep_start]
    F --> G[Wake: button press<br/>or timer expiry]
    G --> H[Boot → reportWakeCause on Serial]
    H --> I[Normal tasks resume]
```

Normal mode draws tens of mA (WiFi on); deep sleep drops the ESP32 to
RTC-only current (µA range at chip level, dominated on a DevKit by the
USB-UART/regulator parasitics — see project report for details).

## 7. MQTT sequence (command path)

```mermaid
sequenceDiagram
    participant U as Dashboard user
    participant B as Broker
    participant E as ESP32 MQTTTask
    participant I as IrrigationTask
    U->>B: publish agrosense/.../command {"cmd":"pump_on"}
    B->>E: onMessage callback
    E->>E: parse + validate JSON (cmd known? value 0..100?)
    E->>I: xQueueSend CommandMsg
    I->>I: sensor fault? manual allowed?
    I-->>E: relay actuated (<=500 ms later)
    E->>B: publish telemetry {pump:"ON", mode:"MANUAL", ...}
```

Topics (device-scoped): `agrosense/agrosense-esp32/telemetry`,
`.../command`, `.../event`, `.../status`. See `docs/api/mqtt-topics.md`.
