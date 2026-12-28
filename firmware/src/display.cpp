#include "display.h"
#include "config.h"
#include "logger.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>

namespace {
const char* TAG = "DISPLAY";
Adafruit_SSD1306 display(Config::OLED_WIDTH, Config::OLED_HEIGHT, &Wire,
                         Config::OLED_RESET_PIN);
bool ready = false;
uint8_t page = 0;
char buf[40];

void out(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  display.println(buf);
}
}  // namespace

namespace Display {

void init() {
  Wire.begin(Config::PIN_OLED_SDA, Config::PIN_OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, Config::OLED_I2C_ADDR)) {
    Logger::error(TAG, "SSD1306 not found at 0x%02X - continuing headless",
                  Config::OLED_I2C_ADDR);
    ready = false;
    return;
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("AgroSense ESP32");
  display.println("Starting...");
  display.display();
  ready = true;
  Logger::info(TAG, "SSD1306 ready on SDA=GPIO%d SCL=GPIO%d",
               Config::PIN_OLED_SDA, Config::PIN_OLED_SCL);
}

bool isReady() { return ready; }

void off() {
  if (!ready) return;
  display.clearDisplay();
  display.display();
  display.ssd1306_command(SSD1306_DISPLAYOFF);
}

void showPage(const SensorData& s, const IrrigationState& irr,
              const NetworkState& net) {
  if (!ready) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  out("AgroSense %s P%d", Config::FIRMWARE_VERSION, page + 1);

  switch (page % 4) {
    case 0:  // Sensors
      if (s.soilValid) out("Soil: %ld %%", (long)s.soilMoisture);
      else display.println("Soil: ERR");
      if (s.dhtValid) {
        out("Temp: %.1f C", (double)s.temperatureC);
        out("Hum:  %.1f %%", (double)s.humidityPct);
      } else {
        display.println("Temp: ERR");
        display.println("Hum:  ERR");
      }
      if (s.lightValid) out("Light: %ld %%", (long)s.lightPct);
      else display.println("Light: ERR");
      break;
    case 1:  // Pump
      out("Mode: %s", modeToString(irr.mode));
      out("Pump: %s", boolToOnOff(irr.pumpOn));
      out("Thresh: %ld %%", (long)irr.thresholdPct);
      out("Cycles: %lu", (unsigned long)irr.pumpCycles);
      if (irr.sensorFault) display.println("!! SENSOR FAULT !!");
      else out("Last: %s", irr.lastStopReason);
      break;
    case 2:  // Network
      out("WiFi: %s (%ld dBm)", net.wifiConnected ? "OK" : "DOWN",
          (long)net.rssiDbm);
      out("IP: %s", net.ipAddress[0] ? net.ipAddress : "-");
      out("MQTT: %s", net.mqttConnected ? "OK" : "DOWN");
      out("Uptime: %lus", (unsigned long)(millis() / 1000));
      break;
    default:  // Status summary
      out("Soil %ld%%  %s", (long)s.soilMoisture,
          irr.pumpOn ? "PUMP ON" : "pump off");
      out("Mode %s", modeToString(irr.mode));
      out("WiFi %s MQTT %s", net.wifiConnected ? "Y" : "N",
          net.mqttConnected ? "Y" : "N");
      out("Free heap: %u", (unsigned)ESP.getFreeHeap());
      break;
  }
  display.display();
  page = (page + 1) % 4;
}

}  // namespace Display
