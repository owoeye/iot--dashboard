// ESP32 light sensor (LDR) -> MQTT demo
// Project: "The Future of Embedded Systems & IoT" webinar demo
//
// What it does:
//   1. Reads an LDR (light-dependent resistor) on GPIO 34 every 2 seconds
//   2. Prints the reading to the Serial Monitor (115200 baud), always
//   3. Publishes it as JSON to an MQTT topic, e.g. {"light_pct":63,"raw":2580}
//   4. Listens on a command topic: "on" / "off" switches the on-board LED
//
// Wiring (see docs/circuit-diagram.png):
//   3V3 -> LDR -> GPIO 34 -> 10k resistor -> GND
//   Bright light = higher reading. Cover the LDR and the value drops.
//
// Libraries (Arduino IDE > Library Manager): PubSubClient (Nick O'Leary)
// Board: "ESP32 Dev Module" (esp32 by Espressif Systems)
//
// NOTE: broker.hivemq.com is a PUBLIC test broker. Anyone who knows your topic
//       names can read and publish to them. Use a unique prefix, send nothing private.
// NOTE: Never commit your real Wi-Fi name and password to a public repository.

#include <WiFi.h>
#include <PubSubClient.h>

// ---- Settings you must change ----
const char* WIFI_SSID  = "YOUR_WIFI_NAME";        // 2.4 GHz only (the ESP32 has no 5 GHz)
const char* WIFI_PASS  = "YOUR_WIFI_PASSWORD";
const char* MQTT_HOST  = "broker.hivemq.com";
const int   MQTT_PORT  = 1883;
const char* TOPIC_DATA = "CHANGE-ME-unique-prefix/light";
const char* TOPIC_CMD  = "CHANGE-ME-unique-prefix/cmd";

// ---- Hardware ----
#define LDR_PIN 34     // ADC1 pin (32, 33, 34, 35, 36, 39). ADC2 pins do not work while Wi-Fi is on.
#define LED_PIN 2      // on-board LED on many ESP32 dev boards

// ---- Timing ----
const unsigned long PUBLISH_EVERY_MS = 2000;
const unsigned long RETRY_EVERY_MS   = 5000;

WiFiClient net;
PubSubClient mqtt(net);

unsigned long lastPublish = 0;
unsigned long lastTry = 0;

// Called by the MQTT library whenever a message arrives on a topic we subscribed to.
void onMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  msg.toLowerCase();
  Serial.print("Command received: ");
  Serial.println(msg);
  if (msg == "on")  digitalWrite(LED_PIN, HIGH);
  if (msg == "off") digitalWrite(LED_PIN, LOW);
}

// Average 16 samples to smooth out noise. Returns 0..4095.
int readLightRaw() {
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(LDR_PIN);
  return sum / 16;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  pinMode(LDR_PIN, INPUT);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  Serial.println("Starting LDR to MQTT demo");
}

void loop() {
  // 1. Sensor first: always runs, even with no Wi-Fi or MQTT
  if (millis() - lastPublish >= PUBLISH_EVERY_MS) {
    lastPublish = millis();
    int raw = readLightRaw();
    int pct = map(raw, 0, 4095, 0, 100);

    char payload[64];
    snprintf(payload, sizeof(payload), "{\"light_pct\":%d,\"raw\":%d}", pct, raw);
    Serial.println(payload);

    if (mqtt.connected()) mqtt.publish(TOPIC_DATA, payload);
  }

  // 2. Network second: retry without blocking the sensor loop
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - lastTry > RETRY_EVERY_MS) {
      lastTry = millis();
      Serial.println("Wi-Fi connecting...");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
  } else if (!mqtt.connected()) {
    if (millis() - lastTry > RETRY_EVERY_MS) {
      lastTry = millis();
      // Client ID must be unique on the broker, so build it from the chip's MAC address.
      String clientId = "esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
      if (mqtt.connect(clientId.c_str())) {
        mqtt.subscribe(TOPIC_CMD);
        Serial.println("MQTT connected");
      } else {
        Serial.print("MQTT failed, state=");
        Serial.println(mqtt.state());
      }
    }
  }

  mqtt.loop();   // keeps the connection alive and delivers incoming messages
}
