// ============================================================
// FILE: Arduino/Sensor/Sensor.ino
// ESP32 SENSOR - MONITOR IoT
// SENSOR: LM35
// ACTUATOR: RELAY + FAN
// NETWORK: WIFI ACCESS POINT
// TCP SERVER: 192.168.4.1:3333
// MAX CLIENTS: 2
// ============================================================

#include <WiFi.h>

// WIFI
const char* WIFI_SSID = "ESP32_VENTILADOR";
const char* WIFI_PASSWORD = "Ventilador2026";

WiFiServer server(3333);

// CLIENTES: ESP32 CONTROL + ANDROID
const int MAX_CLIENTS = 2;
WiFiClient clients[MAX_CLIENTS];
String buffers[MAX_CLIENTS];

// HARDWARE
#define SENSOR_PIN 34
#define FAN_PIN 26

const bool RELAY_ACTIVE_LOW = true;

// VARIABLES
float temperature = 0.0;
float threshold = 30.0;

bool fanState = false;
bool automaticMode = true;

unsigned long lastReading = 0;
const unsigned long READING_INTERVAL = 2000;

// ============================================================
// FAN CONTROL
// ============================================================

void setFan(bool state) {

  fanState = state;

  digitalWrite(
    FAN_PIN,
    RELAY_ACTIVE_LOW
      ? (state ? LOW : HIGH)
      : (state ? HIGH : LOW)
  );
}

// ============================================================
// TEMPERATURE SENSOR
// LM35: 10mV PER DEGREE CELSIUS
// ============================================================

float readTemperature() {

  uint32_t total = 0;

  for (int i = 0; i < 10; i++) {
    total += analogRead(SENSOR_PIN);
    delay(5);
  }

  float average = total / 10.0;

  float voltage = average * 3.3 / 4095.0;

  return voltage * 100.0;
}

// ============================================================
// SEND TO ALL CONNECTED CLIENTS
// ============================================================

void broadcastMessage(String message) {

  for (int i = 0; i < MAX_CLIENTS; i++) {

    if (clients[i] && clients[i].connected()) {
      clients[i].println(message);
    }
  }
}

// ============================================================
// ACK / NACK
// ============================================================

void sendACK(int index, String message) {

  if (clients[index].connected()) {
    clients[index].println("ACK;" + message);
  }

  Serial.println("ACK: " + message);
}

void sendNACK(int index, String message) {

  if (clients[index].connected()) {
    clients[index].println("NACK;" + message);
  }

  Serial.println("NACK: " + message);
}

// ============================================================
// COMMAND PROCESSING
// ============================================================

void processCommand(int index, String command) {

  command.trim();

  if (!command.startsWith("CMD;")) {
    sendNACK(index, "INVALID_FORMAT");
    return;
  }

  if (command == "CMD;FAN;ON") {

    automaticMode = false;
    setFan(true);

    sendACK(index, "FAN;ON");
    return;
  }

  if (command == "CMD;FAN;OFF") {

    automaticMode = false;
    setFan(false);

    sendACK(index, "FAN;OFF");
    return;
  }

  if (command == "CMD;MODE;AUTO") {

    automaticMode = true;

    setFan(temperature >= threshold);

    sendACK(index, "MODE;AUTO");
    return;
  }

  if (command == "CMD;MODE;MANUAL") {

    automaticMode = false;

    sendACK(index, "MODE;MANUAL");
    return;
  }

  if (command.startsWith("CMD;THRESHOLD;")) {

    String value = command.substring(14);

    if (value.length() == 0 || value.length() > 6) {
      sendNACK(index, "INVALID_THRESHOLD");
      return;
    }

    for (int i = 0; i < value.length(); i++) {

      char c = value.charAt(i);

      if (!isDigit(c) && c != '.') {
        sendNACK(index, "INVALID_THRESHOLD");
        return;
      }
    }

    float newThreshold = value.toFloat();

    if (newThreshold < 5.0 || newThreshold > 60.0) {
      sendNACK(index, "THRESHOLD_OUT_OF_RANGE");
      return;
    }

    threshold = newThreshold;

    if (automaticMode) {
      setFan(temperature >= threshold);
    }

    sendACK(index, "THRESHOLD;" + String(threshold, 1));
    return;
  }

  sendNACK(index, "UNKNOWN_COMMAND");
}

// ============================================================
// CLIENT MANAGEMENT
// ============================================================

void manageClients() {

  WiFiClient incoming = server.available();

  if (incoming) {

    bool assigned = false;

    for (int i = 0; i < MAX_CLIENTS; i++) {

      if (!clients[i] || !clients[i].connected()) {

        clients[i].stop();

        clients[i] = incoming;

        buffers[i] = "";

        clients[i].println("CONNECTED;ESP32_SENSOR");

        Serial.print("CLIENT CONNECTED: ");
        Serial.println(i);

        assigned = true;
        break;
      }
    }

    if (!assigned) {
      incoming.println("ERROR;MAX_CLIENTS");
      incoming.stop();
    }
  }

  for (int i = 0; i < MAX_CLIENTS; i++) {

    if (clients[i] && !clients[i].connected()) {

      clients[i].stop();
      buffers[i] = "";

      Serial.print("CLIENT DISCONNECTED: ");
      Serial.println(i);
    }
  }
}

// ============================================================
// RECEIVE COMMANDS FROM ALL CLIENTS
// ============================================================

void receiveCommands() {

  for (int i = 0; i < MAX_CLIENTS; i++) {

    if (!clients[i] || !clients[i].connected()) {
      continue;
    }

    while (clients[i].available()) {

      char c = clients[i].read();

      if (c == '\n') {

        buffers[i].trim();

        if (buffers[i].length() > 0) {
          processCommand(i, buffers[i]);
        }

        buffers[i] = "";
      }

      else if (c != '\r') {

        if (buffers[i].length() < 80) {
          buffers[i] += c;
        } else {
          buffers[i] = "";
          sendNACK(i, "MESSAGE_TOO_LONG");
        }
      }
    }
  }
}

// ============================================================
// AUTOMATIC MODE
// ============================================================

void automaticControl() {

  if (!automaticMode) return;

  setFan(temperature >= threshold);
}

// ============================================================
// TELEMETRY
// ============================================================

void sendTelemetry() {

  String message =
    "DATA;" +
    String(temperature, 1) +
    ";FAN;" +
    String(fanState ? "ON" : "OFF") +
    ";MODE;" +
    String(automaticMode ? "AUTO" : "MANUAL") +
    ";THRESHOLD;" +
    String(threshold, 1);

  broadcastMessage(message);

  Serial.println(message);
}

// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  pinMode(SENSOR_PIN, INPUT);
  pinMode(FAN_PIN, OUTPUT);

  setFan(false);

  analogReadResolution(12);
  analogSetPinAttenuation(SENSOR_PIN, ADC_11db);

  WiFi.mode(WIFI_AP);

  WiFi.softAP(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  server.begin();

  Serial.println("================================");
  Serial.println("MONITOR IoT - ESP32 SENSOR");
  Serial.println("================================");

  Serial.print("SSID: ");
  Serial.println(WIFI_SSID);

  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  Serial.println("TCP PORT: 3333");
  Serial.println("MAX CLIENTS: 2");
}

// ============================================================
// MAIN LOOP
// ============================================================

void loop() {

  manageClients();

  receiveCommands();

  if (millis() - lastReading >= READING_INTERVAL) {

    lastReading = millis();

    temperature = readTemperature();

    automaticControl();

    sendTelemetry();
  }

  delay(5);
}
