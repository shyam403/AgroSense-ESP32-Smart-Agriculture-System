#include "sensors.h"
#include "config.h"
#include "calibration.h"
#include "logger.h"
#include <DHT.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace {
const char* TAG = "SENSORS";
DHT dht(Config::PIN_DHT22, DHT22);
SemaphoreHandle_t mutex = nullptr;
SensorData data = {NAN, NAN, -1, -1, false, false, false, 0, 0};
int soilWindow[Config::SENSOR_FILTER_SAMPLES] = {0};
int lightWindow[Config::SENSOR_FILTER_SAMPLES] = {0};
int windowIdx = 0;
int windowCount = 0;
uint8_t dhtFailures = 0;

int32_t readAdcAveraged(int pin) {
  long sum = 0;
  for (int i = 0; i < Config::ADC_READ_SAMPLES; ++i) sum += analogRead(pin);
  return (int32_t)(sum / Config::ADC_READ_SAMPLES);
}

// Pushes a sample into the circular moving-average window, returns average.
int32_t filteredValue(int* window, int32_t v) {
  window[windowIdx] = (int)v;
  long sum = 0;
  const int n = windowCount < Config::SENSOR_FILTER_SAMPLES
                    ? windowCount + 1 : Config::SENSOR_FILTER_SAMPLES;
  for (int i = 0; i < n; ++i) sum += window[i];
  return (int32_t)(sum / n);
}

bool validClimate(float t, float h) {
  return !isnan(t) && !isnan(h) && t >= -40.0f && t <= 85.0f && h >= 0.0f && h <= 100.0f;
}
}  // namespace

namespace Sensors {

void init() {
  mutex = xSemaphoreCreateMutex();
  pinMode(Config::PIN_SOIL_MOISTURE, INPUT);
  pinMode(Config::PIN_LDR, INPUT);
  analogReadResolution(Config::ADC_RESOLUTION_BITS);
  dht.begin();
  Logger::info(TAG, "initialised (soil=GPIO%d LDR=GPIO%d DHT22=GPIO%d)",
               Config::PIN_SOIL_MOISTURE, Config::PIN_LDR, Config::PIN_DHT22);
}

bool readAll() {
  // --- Soil moisture (capacitive probe on ADC1) ---
  const int32_t rawSoil = readAdcAveraged(Config::PIN_SOIL_MOISTURE);
  const int32_t soilPct = Calibration::soilMoisturePercent(
      rawSoil, Config::SOIL_ADC_DRY, Config::SOIL_ADC_WET);
  const bool soilOk = (rawSoil >= 0 && rawSoil <= Config::ADC_MAX_VALUE && soilPct >= 0);

  // --- Light (LDR divider on ADC1) ---
  const int32_t rawLight = readAdcAveraged(Config::PIN_LDR);
  const int32_t lightPct = Calibration::lightPercent(
      rawLight, Config::LDR_ADC_DARK, Config::LDR_ADC_BRIGHT);
  const bool lightOk = (rawLight >= 0 && rawLight <= Config::ADC_MAX_VALUE && lightPct >= 0);

  // --- Temperature / humidity (DHT22, single-wire) ---
  const float temp = dht.readTemperature();
  const float hum = dht.readHumidity();
  const bool dhtOk = validClimate(temp, hum);

  if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    data.soilMoisture = soilOk ? filteredValue(soilWindow, soilPct) : -1;
    data.lightPct = lightOk ? filteredValue(lightWindow, lightPct) : -1;
    data.soilValid = soilOk;
    data.lightValid = lightOk;
    if (dhtOk) {
      data.temperatureC = temp;
      data.humidityPct = hum;
      data.dhtValid = true;
      dhtFailures = 0;
    } else {
      data.dhtValid = false;
      ++dhtFailures;
      Logger::warn(TAG, "DHT22 read failed (%u consecutive)", dhtFailures);
    }
    data.sampleCount++;
    if (soilOk) data.lastUpdateMs = millis();
    xSemaphoreGive(mutex);
  }

  if (!soilOk) Logger::warn(TAG, "soil ADC out of range: %ld", (long)rawSoil);
  ++windowIdx;
  if (windowIdx >= Config::SENSOR_FILTER_SAMPLES) windowIdx = 0;
  if (windowCount < Config::SENSOR_FILTER_SAMPLES) windowCount++;
  return soilOk;
}

bool getData(SensorData& out) {
  if (!mutex) return false;
  bool ok = false;
  if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    out = data;
    ok = (data.sampleCount > 0);
    xSemaphoreGive(mutex);
  }
  return ok;
}

bool hasFault() {
  SensorData s;
  if (!getData(s)) return true;
  return !s.soilValid || !s.dhtValid;
}

}  // namespace Sensors
