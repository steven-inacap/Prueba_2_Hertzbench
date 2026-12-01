/*
  MonitorIoT - ESP32 SENSOR
  HertzBench node: sensor, DHCP address 192.168.4.12
  HTTP:
    GET /telemetry -> plain text temperature in Celsius

  For HertzBench, leave SIMULATED_SENSOR = 1.
  For a physical LM35 connected to GPIO34, set it to 0.
*/

#include <WiFi.h>
#include <WebServer.h>

static const char* WIFI_SSID = "Espressif";
static const char* WIFI_PASSWORD = "";
static const int WIFI_CHANNEL = 5;

static const int LM35_PIN = 34;
static const bool SIMULATED_SENSOR = true;

WebServer server(80);
unsigned long lastLogMs = 0;

float readTemperatureC() {
  if (SIMULATED_SENSOR) {
    // Deterministic changing temperature for repeatable simulation.
    const float phase = (millis() % 30000UL) / 30000.0f * 6.2831853f;
    return 27.0f + 5.0f * sinf(phase);
  }

  const int raw = analogRead(LM35_PIN);
  const float voltage = (raw / 4095.0f) * 3.3f;
  return voltage * 100.0f; // LM35: 10 mV per degree Celsius
}

void handleTelemetry() {
  const float temperature = readTemperatureC();
  Serial.printf("telemetry temp=%.1f\n", temperature);
  server.send(200, "text/plain", String(temperature, 1));
}

void handleNotFound() {
  server.send(404, "text/plain", "not found");
}

void setup() {
  Serial.begin(115200);
  delay(200);

  analogReadResolution(12);
  pinMode(LM35_PIN, INPUT);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);

  Serial.println("sensor connecting wifi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(100);
  }

  Serial.printf("sensor wifi ip=%s\n", WiFi.localIP().toString().c_str());

  server.on("/telemetry", HTTP_GET, handleTelemetry);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println("sensor http ready");
}

void loop() {
  server.handleClient();

  if (millis() - lastLogMs >= 5000) {
    lastLogMs = millis();
    Serial.printf("sensor alive temp=%.1f\n", readTemperatureC());
  }
}
