#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

#include "Median.h"
#include "Moisture.h"
#include "viewer_html.h"

const char* ssid = "Remote Sensor";
const char* password = "agri-nova";

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

enum PIN_NUM {
  PIN_THERMO = 33,
  PIN_TDS = 32,
  PIN_MOIST_RESISTIVE = 35,
  PIN_MOIST_CAPACITIVE = 34
};

namespace THERMO {
const float B_COEFFICIENT = 3435.0;
const float NOMINAL_RESISTANCE = 10000.0;
const float NOMINAL_TEMPERATURE = 25.0;
const float SERIES_RESISTANCE = 10000.0;
const float ADC_MAX_VALUE = 4095.0;
int buffer[100];
Median<int> median{buffer, 100};
}

namespace TDS {
const float VREF = 3.3;
const float ADC_MAX_VALUE = 4095.0;
const float TDS_TO_EC_FACTOR = 2.0;
int buffer[100];
Median<int> median{buffer, 100};
}

namespace MOISTURE {
int resistiveBuffer[31];
Median<int> resistiveMedian{resistiveBuffer, 31};
int capacitiveBuffer[31];
Median<int> capacitiveMedian{capacitiveBuffer, 31};

// Starting estimates scaled from the manufacturer's 10-bit examples.
// Calibrate both endpoints in the actual soil and update these values.
const SoilMoisture::Calibration RESISTIVE_CALIBRATION{1200, 3600};
const SoilMoisture::Calibration CAPACITIVE_CALIBRATION{2080, 1040};
}

void onWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
               AwsEventType type, void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.printf("WebSocket client connected: %u\n", client->id());
  } else if (type == WS_EVT_DISCONNECT) {
    Serial.printf("WebSocket client disconnected: %u\n", client->id());
  }
}

float calc_temperature(int adcValue) {
  if (adcValue <= 0 || adcValue >= THERMO::ADC_MAX_VALUE) {
    return NAN;
  }

  const float resistance =
      THERMO::SERIES_RESISTANCE *
      ((THERMO::ADC_MAX_VALUE / static_cast<float>(adcValue)) - 1.0);
  if (resistance <= 0.0) {
    return NAN;
  }

  float steinhart = log(resistance / THERMO::NOMINAL_RESISTANCE);
  steinhart /= THERMO::B_COEFFICIENT;
  steinhart += 1.0 / (THERMO::NOMINAL_TEMPERATURE + 273.15);
  return (1.0 / steinhart) - 273.15;
}

float calc_tds(int adcValue, float temperature) {
  if (adcValue < 0 || !isfinite(temperature)) {
    return NAN;
  }

  const float voltage =
      adcValue * TDS::VREF / TDS::ADC_MAX_VALUE;
  const float compensationCoefficient =
      1.0 + 0.02 * (temperature - 25.0);
  if (compensationCoefficient <= 0.0) {
    return NAN;
  }

  const float compensatedVoltage = voltage / compensationCoefficient;
  return (133.42 * compensatedVoltage * compensatedVoltage * compensatedVoltage
          - 255.86 * compensatedVoltage * compensatedVoltage
          + 857.39 * compensatedVoltage) * 0.5;
}

String jsonNumber(float value, uint8_t decimals) {
  return isfinite(value) ? String(static_cast<double>(value), decimals)
                         : String("null");
}

void setup() {
  Serial.begin(115200);

  THERMO::median.init();
  TDS::median.init();
  MOISTURE::resistiveMedian.init();
  MOISTURE::capacitiveMedian.init();

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_THERMO, ADC_11db);
  analogSetPinAttenuation(PIN_TDS, ADC_11db);
  analogSetPinAttenuation(PIN_MOIST_RESISTIVE, ADC_11db);
  analogSetPinAttenuation(PIN_MOIST_CAPACITIVE, ADC_11db);

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(ssid, password)) {
    Serial.println("Failed to start WiFi access point.");
    while (true) {
      delay(1000);
    }
  }
  Serial.print("Access Point \"");
  Serial.print(ssid);
  Serial.println("\" started.");
  Serial.print("IP address: ");
  Serial.println(WiFi.softAPIP());

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send_P(200, "text/html", SCRIPT_HTML);
  });
  server.begin();
}

void loop() {
  static unsigned long lastSendTime = 0;
  const unsigned long currentTime = millis();

  const float temperature =
      calc_temperature(THERMO::median.calc(analogRead(PIN_THERMO)));
  const float ecMilliSiemens =
      calc_tds(TDS::median.calc(analogRead(PIN_TDS)), temperature) *
      TDS::TDS_TO_EC_FACTOR / 1000.0;
  const int resistiveRaw =
      MOISTURE::resistiveMedian.calc(analogRead(PIN_MOIST_RESISTIVE));
  const int capacitiveRaw =
      MOISTURE::capacitiveMedian.calc(analogRead(PIN_MOIST_CAPACITIVE));

  ws.cleanupClients();
  if (currentTime - lastSendTime >= 1000) {
    lastSendTime = currentTime;

    String jsonData;
    jsonData.reserve(180);
    jsonData = "{\"temperature\":";
    jsonData += jsonNumber(temperature, 2);
    jsonData += ",\"ec\":";
    jsonData += jsonNumber(ecMilliSiemens, 2);
    jsonData += ",\"resistiveMoisture\":{\"percent\":";
    jsonData += String(SoilMoisture::percent(
        resistiveRaw, MOISTURE::RESISTIVE_CALIBRATION));
    jsonData += ",\"raw\":";
    jsonData += String(resistiveRaw);
    jsonData += "},\"capacitiveMoisture\":{\"percent\":";
    jsonData += String(SoilMoisture::percent(
        capacitiveRaw, MOISTURE::CAPACITIVE_CALIBRATION));
    jsonData += ",\"raw\":";
    jsonData += String(capacitiveRaw);
    jsonData += "}}";

    ws.textAll(jsonData);
    Serial.println(jsonData);
  }

  delay(10);
}
