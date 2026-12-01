/*
  MonitorIoT - ESP32 CONTROL
  HertzBench node: control, DHCP address 192.168.4.11
  Sensor node:     192.168.4.12

  Android API:
    GET /status
    GET /control?mode=AUTO&threshold=30
    GET /control?mode=MANUAL&fan=ON
    GET /control?mode=MANUAL&fan=OFF

  GPIO26 controls the fan relay. Set RELAY_ACTIVE_HIGH to match your relay module.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

static const char* WIFI_SSID = "Espressif";
static const char* WIFI_PASSWORD = "";
static const int WIFI_CHANNEL = 5;

static const char* SENSOR_URL = "http://192.168.4.12/telemetry";
static const int RELAY_PIN = 26;
static const bool RELAY_ACTIVE_HIGH = true;

WebServer server(80);

enum FanMode { MODE_AUTO, MODE_MANUAL };
FanMode fanMode = MODE_AUTO;

bool fanOn = false;
bool sensorOnline = false;
float temperatureC = 0.0f;
float thresholdC = 30.0f;

unsigned long lastSensorPollMs = 0;
unsigned long lastControlMs = 0;

void writeRelay() {
  const int onLevel = RELAY_ACTIVE_HIGH ? HIGH : LOW;
  const int offLevel = RELAY_ACTIVE_HIGH ? LOW : HIGH;
  digitalWrite(RELAY_PIN, fanOn ? onLevel : offLevel);
}

void applyAutomaticControl() {
  if (fanMode != MODE_AUTO || !sensorOnline) return;

  if (temperatureC >= thresholdC) {
    fanOn = true;
  } else if (temperatureC <= thresholdC - 2.0f) {
    fanOn = false;
  }

  writeRelay();
}

void pollSensor() {
  HTTPClient http;
  http.setTimeout(1200);

  if (!http.begin(SENSOR_URL)) {
    sensorOnline = false;
    return;
  }

  const int code = http.GET();

  if (code == HTTP_CODE_OK) {
    const String body = http.getString();
    temperatureC = body.toFloat();
    sensorOnline = true;
    applyAutomaticControl();
  } else {
    sensorOnline = false;
    Serial.printf("sensor request failed http=%d\n", code);
  }

  http.end();
}

String makeStatusJson() {
  String json = "{";
  json += "\"temperature\":" + String(temperatureC, 1) + ",";
  json += "\"sensorOnline\":" + String(sensorOnline ? "true" : "false") + ",";
  json += "\"fan\":\"" + String(fanOn ? "ON" : "OFF") + "\",";
  json += "\"mode\":\"" + String(fanMode == MODE_AUTO ? "AUTO" : "MANUAL") + "\",";
  json += "\"threshold\":" + String(thresholdC, 1);
  json += "}";
  return json;
}

void handleStatus() {
  Serial.println("http GET /status");
  server.send(200, "application/json", makeStatusJson());
}

void handleControl() {
  if (server.hasArg("threshold")) {
    thresholdC = constrain(server.arg("threshold").toFloat(), 10.0f, 60.0f);
  }

  if (server.hasArg("mode")) {
    String mode = server.arg("mode");
    mode.toUpperCase();

    if (mode == "AUTO") {
      fanMode = MODE_AUTO;
    } else if (mode == "MANUAL") {
      fanMode = MODE_MANUAL;
    } else {
      server.send(400, "text/plain", "invalid mode");
      return;
    }
  }

  if (fanMode == MODE_MANUAL && server.hasArg("fan")) {
    String fan = server.arg("fan");
    fan.toUpperCase();

    if (fan == "ON") {
      fanOn = true;
    } else if (fan == "OFF") {
      fanOn = false;
    } else {
      server.send(400, "text/plain", "invalid fan state");
      return;
    }
  }

  applyAutomaticControl();
  writeRelay();

  Serial.printf("command mode=%s fan=%s threshold=%.1f\n",
                fanMode == MODE_AUTO ? "AUTO" : "MANUAL",
                fanOn ? "ON" : "OFF",
                thresholdC);

  server.send(200, "application/json", makeStatusJson());
}

void handleNotFound() {
  server.send(404, "text/plain", "not found");
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(RELAY_PIN, OUTPUT);
  writeRelay();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);

  Serial.println("control connecting wifi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(100);
  }

  Serial.printf("control wifi ip=%s\n", WiFi.localIP().toString().c_str());

  server.on("/status", HTTP_GET, handleStatus);
  server.on("/control", HTTP_GET, handleControl);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println("control api ready");
}

void loop() {
  server.handleClient();

  if (millis() - lastSensorPollMs >= 1000) {
    lastSensorPollMs = millis();
    pollSensor();
  }

  if (millis() - lastControlMs >= 500) {
    lastControlMs = millis();
    applyAutomaticControl();
    writeRelay();
  }
}
