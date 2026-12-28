#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------------------
// AgroSense ESP32 - central configuration
// Pin allocation (verified against ESP32 ADC1 constraints):
//   GPIO34 / GPIO35 are ADC1 input-only pins -> safe with WiFi enabled.
//   GPIO4 is a general-purpose pin suitable for the DHT22 1-Wire bus.
//   GPIO26 / GPIO25 are normal outputs for relay and status LED.
//   GPIO21 / GPIO22 are the default I2C pins for the SSD1306 OLED.
//   GPIO33 (RTC-capable) is used as the deep-sleep ext0 wake-up button.
// ---------------------------------------------------------------------------
namespace Config {

// ---- Pins -----------------------------------------------------------------
constexpr int PIN_SOIL_MOISTURE   = 34;  // ADC1_CH6, input-only
constexpr int PIN_LDR             = 35;  // ADC1_CH7, input-only
constexpr int PIN_DHT22           = 4;
constexpr int PIN_RELAY           = 26;
constexpr int PIN_OLED_SDA        = 21;
constexpr int PIN_OLED_SCL        = 22;
constexpr int PIN_WAKE_BUTTON     = 33;  // RTC GPIO, ext0 wake-up
constexpr int PIN_STATUS_LED      = 25;

// ---- OLED -----------------------------------------------------------------
constexpr int OLED_WIDTH          = 128;
constexpr int OLED_HEIGHT         = 64;
constexpr int OLED_RESET_PIN      = -1;
constexpr uint8_t OLED_I2C_ADDR   = 0x3C;

// ---- ADC ------------------------------------------------------------------
constexpr int ADC_RESOLUTION_BITS = 12;          // 0..4095
constexpr int ADC_MAX_VALUE       = 4095;
constexpr int ADC_READ_SAMPLES    = 8;           // averaged per read

// ---- Soil calibration (capacitive sensor, default values) -----------------
// Dry air reading is HIGH on most capacitive modules; wet soil reads LOW.
// These constants are tunable from the dashboard / calibration module.
constexpr int SOIL_ADC_DRY        = 3200;        // ADC value in dry soil/air
constexpr int SOIL_ADC_WET        = 1200;        // ADC value fully saturated
constexpr int LDR_ADC_DARK        = 3500;        // ADC value in darkness
constexpr int LDR_ADC_BRIGHT      = 300;         // ADC value in bright light

// ---- Irrigation defaults --------------------------------------------------
constexpr int IRRIGATION_THRESHOLD_DEFAULT = 35; // % soil moisture -> start
constexpr int IRRIGATION_HYSTERESIS        = 8;  // % band to stop (avoid chatter)
constexpr uint32_t PUMP_MAX_RUNTIME_MS     = 60000UL;  // hard safety timeout
constexpr uint32_t PUMP_COOLDOWN_MS        = 30000UL;  // rest between cycles

// ---- Task timing (ms) -----------------------------------------------------
constexpr uint32_t SENSOR_PERIOD_MS        = 2000UL;
constexpr uint32_t IRRIGATION_PERIOD_MS    = 500UL;
constexpr uint32_t DISPLAY_PERIOD_MS       = 500UL;
constexpr uint32_t NETWORK_PERIOD_MS       = 1000UL;
constexpr uint32_t MQTT_PERIOD_MS          = 200UL;
constexpr uint32_t MQTT_PUBLISH_PERIOD_MS  = 5000UL;
constexpr uint32_t WIFI_RECONNECT_MS       = 5000UL;

// ---- Filtering ------------------------------------------------------------
constexpr int SENSOR_FILTER_SAMPLES        = 5;  // moving-average window

// ---- Power management -----------------------------------------------------
constexpr uint64_t DEEP_SLEEP_TIMER_US     = 300ULL * 1000000ULL; // 5 minutes
constexpr uint32_t BUTTON_SLEEP_HOLD_MS    = 1500UL;              // long-press

// ---- Identity -------------------------------------------------------------
constexpr const char* DEVICE_ID            = "agrosense-esp32";
constexpr const char* FIRMWARE_VERSION     = "1.0.0";

// MQTT topics (device-scoped to avoid collisions on shared brokers)
constexpr const char* TOPIC_TELEMETRY      = "agrosense/agrosense-esp32/telemetry";
constexpr const char* TOPIC_EVENT          = "agrosense/agrosense-esp32/event";
constexpr const char* TOPIC_STATUS         = "agrosense/agrosense-esp32/status";
constexpr const char* TOPIC_COMMAND        = "agrosense/agrosense-esp32/command";

// ---- Credentials (override at build time, NEVER commit real secrets) ------
// Build example:  pio run -e esp32dev --build-flag 'WIFI_SSID="HomeNet"'
//                 --build-flag 'WIFI_PASSWORD="..."' etc. See firmware/README.
#ifndef WIFI_SSID
#define WIFI_SSID "YOUR_WIFI_SSID"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif
#ifndef MQTT_BROKER_HOST
#define MQTT_BROKER_HOST "broker.hivemq.com"
#endif
#ifndef MQTT_BROKER_PORT
#define MQTT_BROKER_PORT 1883
#endif
#ifndef MQTT_USERNAME
#define MQTT_USERNAME ""
#endif
#ifndef MQTT_PASSWORD
#define MQTT_PASSWORD ""
#endif
#ifndef OTA_HOSTNAME
#define OTA_HOSTNAME "agrosense-esp32"
#endif
#ifndef OTA_PASSWORD
#define OTA_PASSWORD "change-me-ota-password"
#endif

// Relay modules on the market are most commonly ACTIVE-LOW. Set to true for
// those; the Wokwi simulation uses an LED wired active-high (see platformio).
#ifdef RELAY_ACTIVE_LOW
constexpr bool RELAY_ACTIVE_LOW = true;
#else
constexpr bool RELAY_ACTIVE_LOW = false;
#endif

}  // namespace Config
