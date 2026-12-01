// ============================================================
// FILE: Arduino/Control/Control.ino
// ESP32 CONTROL
// CONNECTS TO ESP32 SENSOR
// ============================================================

#include <WiFi.h>

const char* WIFI_SSID = "ESP32_VENTILADOR";
const char* WIFI_PASSWORD = "Ventilador2026";

const char* SERVER_IP = "192.168.4.1";

const uint16_t SERVER_PORT = 3333;

WiFiClient client;

String serialBuffer;
String networkBuffer;

unsigned long lastReconnect = 0;

const unsigned long RECONNECT_INTERVAL = 3000;

// ============================================================
// WIFI
// ============================================================

void connectWiFi() {

  WiFi.mode(WIFI_STA);

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

// ============================================================
// TCP CONNECTION
// ============================================================

void connectServer() {

  if (client.connected()) return;

  if (millis() - lastReconnect < RECONNECT_INTERVAL) {
    return;
  }

  lastReconnect = millis();

  client.stop();

  Serial.println("Connecting ESP32 Sensor...");

  if (client.connect(SERVER_IP, SERVER_PORT)) {

    Serial.println("TCP CONNECTED");

  } else {

    Serial.println("TCP CONNECTION FAILED");
  }
}

// ============================================================
// SEND COMMAND
// ============================================================

void sendCommand(String command) {

  if (!client.connected()) {

    Serial.println("ERROR: SENSOR DISCONNECTED");

    return;
  }

  client.println(command);

  Serial.print("SENT: ");
  Serial.println(command);
}

// ============================================================
// SERIAL COMMANDS
// ============================================================

void processSerialCommand(String command) {

  command.trim();
  command.toUpperCase();

  if (command == "ON") {

    sendCommand("CMD;FAN;ON");

  } else if (command == "OFF") {

    sendCommand("CMD;FAN;OFF");

  } else if (command == "AUTO") {

    sendCommand("CMD;MODE;AUTO");

  } else if (command == "MANUAL") {

    sendCommand("CMD;MODE;MANUAL");

  } else if (command.startsWith("THRESHOLD ")) {

    String value = command.substring(10);

    float threshold = value.toFloat();

    if (value.length() > 0 &&
        threshold >= 5.0 &&
        threshold <= 60.0) {

      sendCommand("CMD;THRESHOLD;" + value);

    } else {

      Serial.println("INVALID THRESHOLD");
    }

  } else {

    Serial.println("UNKNOWN COMMAND");

    Serial.println("ON / OFF / AUTO / MANUAL / THRESHOLD 30");
  }
}

// ============================================================
// RECEIVE SENSOR MESSAGES
// ============================================================

void receiveMessages() {

  while (client.connected() && client.available()) {

    char c = client.read();

    if (c == '\n') {

      networkBuffer.trim();

      if (networkBuffer.length() > 0) {

        Serial.print("SENSOR: ");
        Serial.println(networkBuffer);
      }

      networkBuffer = "";

    } else if (c != '\r') {

      if (networkBuffer.length() < 200) {

        networkBuffer += c;

      } else {

        networkBuffer = "";

        Serial.println("MESSAGE TOO LONG");
      }
    }
  }
}

// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  Serial.println("ESP32 CONTROL");

  connectWiFi();
}

// ============================================================
// LOOP
// ============================================================

void loop() {

  if (WiFi.status() != WL_CONNECTED) {

    WiFi.reconnect();
  }

  connectServer();

  receiveMessages();

  while (Serial.available()) {

    char c = Serial.read();

    if (c == '\n') {

      processSerialCommand(serialBuffer);

      serialBuffer = "";

    } else if (c != '\r') {

      if (serialBuffer.length() < 80) {

        serialBuffer += c;

      } else {

        serialBuffer = "";

        Serial.println("COMMAND TOO LONG");
      }
    }
  }

  delay(5);
}
