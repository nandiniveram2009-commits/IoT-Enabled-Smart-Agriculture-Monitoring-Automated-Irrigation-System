#include <WiFi.h>
#include <PubSubClient.h>
#include <HTTPClient.h>
#include "DHT.h"
#include "config.h"

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastPublishTime      = 0;
unsigned long lastReconnectAttempt = 0;
unsigned long lastThingSpeakTime   = 0;
unsigned long pumpStartTime        = 0;

bool pumpState = false;
bool autoMode  = true;

// -------- Relay Control (Handles Active-LOW / Active-HIGH) --------
void writeRelayPin(bool on) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, on ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  }
}

void setPump(bool turnOn) {
  if (turnOn == pumpState) return;

  pumpState = turnOn;
  writeRelayPin(pumpState);

  if (pumpState) {
    pumpStartTime = millis();
    if (client.connected()) client.publish(TOPIC_STATUS, "PumpON", true);
    Serial.println("[ACTUATOR] Pump turned ON");
  } else {
    if (client.connected()) client.publish(TOPIC_STATUS, "PumpOFF", true);
    Serial.println("[ACTUATOR] Pump turned OFF");
  }
}

// -------- Averaged ADC Reader (Reduces ESP32 ADC Noise) --------
int readAveragedADC(int pin, int samples = 10) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(5);
  }
  return (int)(sum / samples);
}

// -------- MQTT Subscription Callback --------
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  msg.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();
  Serial.printf("[MQTT RX] %s -> %s\n", topic, msg.c_str());

  if (String(topic) == TOPIC_CMD) {
    if (msg.equalsIgnoreCase("ON")) {
      autoMode = false;
      setPump(true);
    } else if (msg.equalsIgnoreCase("OFF")) {
      autoMode = false;
      setPump(false);
    } else if (msg.equalsIgnoreCase("AUTO")) {
      autoMode = true;
      Serial.println("[MODE] Switched to AUTO");
    }
  }
}

// -------- Wi-Fi Connection --------
void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.printf("Connecting to Wi-Fi (%s)", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WIFI] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\n[WIFI] Connection timeout, will retry...");
  }
}

// -------- Non-Blocking MQTT Reconnect --------
bool reconnectMQTT() {
  String clientId = "farmNode1-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[MQTT] Connecting as %s... ", clientId.c_str());

  if (client.connect(clientId.c_str(), TOPIC_STATUS, 1, true, "Offline")) {
    Serial.println("Connected!");
    client.publish(TOPIC_STATUS, pumpState ? "PumpON" : "PumpOFF", true);
    client.subscribe(TOPIC_CMD);
    return true;
  } else {
    Serial.printf("Failed (rc=%d)\n", client.state());
    return false;
  }
}

// -------- Optional Step 5: Direct ThingSpeak Upload --------
void sendToThingSpeak(float temp, float hum, int soilPct, int lightPct, bool pumpOn) {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=" + String(TS_WRITE_API_KEY) +
               "&field1=" + (isnan(temp) ? "" : String(temp, 1)) +
               "&field2=" + (isnan(hum)  ? "" : String(hum, 1)) +
               "&field3=" + String(soilPct) +
               "&field4=" + String(lightPct) +
               "&field5=" + String(pumpOn ? 1 : 0);

  http.begin(url);
  int httpCode = http.GET();
  if (httpCode > 0) {
    Serial.printf("[ThingSpeak] HTTP %d | Entry: %s\n", httpCode, http.getString().c_str());
  } else {
    Serial.printf("[ThingSpeak] Error: %s\n", http.errorToString(httpCode).c_str());
  }
  http.end();
}

void setup() {
  Serial.begin(115200);

  // Force pump OFF immediately before peripherals initialize
  pinMode(RELAY_PIN, OUTPUT);
  writeRelayPin(false);

  dht.begin();
  analogReadResolution(12); // 0 - 4095

  connectWiFi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(mqttCallback);
}

void loop() {
  unsigned long now = millis();

  // 1. Maintain Wi-Fi & MQTT
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  if (WiFi.status() == WL_CONNECTED && !client.connected()) {
    if (now - lastReconnectAttempt > 5000) {
      lastReconnectAttempt = now;
      if (reconnectMQTT()) lastReconnectAttempt = 0;
    }
  }
  client.loop();

  // 2. Local Safety Watchdog (cuts pump after MAX_PUMP_RUNTIME_MS)
  if (pumpState && (now - pumpStartTime >= MAX_PUMP_RUNTIME_MS)) {
    Serial.println("[SAFETY] Max pump runtime reached! Forcing OFF.");
    autoMode = false;
    setPump(false);
  }

  // 3. Periodic Sensing, Hysteresis & Publishing
  if (now - lastPublishTime >= PUBLISH_INTERVAL_MS || (ENABLE_DEEP_SLEEP && lastPublishTime == 0)) {
    lastPublishTime = now;

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    int soilRaw = readAveragedADC(SOIL_PIN);
    int ldrRaw  = readAveragedADC(LDR_PIN);

    // Capacitive sensor: higher ADC = drier, lower ADC = wetter
    int soilPct  = constrain(map(soilRaw, SOIL_DRY_ADC, SOIL_WET_ADC, 0, 100), 0, 100);
    int lightPct = constrain(map(ldrRaw, 0, 4095, 0, 100), 0, 100);

    // Local Hysteresis Automation
    if (autoMode) {
      if (!pumpState && soilPct < MOISTURE_ON_PCT) {
        setPump(true);
      } else if (pumpState && soilPct > MOISTURE_OFF_PCT) {
        setPump(false);
      }
    }

    // Build Valid JSON (guard NaN from DHT22)
    char msg[256];
    if (isnan(t) || isnan(h)) {
      Serial.println("[WARN] DHT22 read returned NaN");
      snprintf(msg, sizeof(msg),
        "{\"temp\":null,\"hum\":null,\"soil_raw\":%d,\"soil_pct\":%d,\"light_pct\":%d,\"pump\":%d,\"mode\":\"%s\"}",
        soilRaw, soilPct, lightPct, pumpState ? 1 : 0, autoMode ? "AUTO" : "MANUAL");
    } else {
      snprintf(msg, sizeof(msg),
        "{\"temp\":%.1f,\"hum\":%.1f,\"soil_raw\":%d,\"soil_pct\":%d,\"light_pct\":%d,\"pump\":%d,\"mode\":\"%s\"}",
        t, h, soilRaw, soilPct, lightPct, pumpState ? 1 : 0, autoMode ? "AUTO" : "MANUAL");
    }

    Serial.printf("[MQTT TX] %s\n", msg);
    if (client.connected()) {
      client.publish(TOPIC_DATA, msg);
    }

    // Optional ThingSpeak Update
    if (ENABLE_THINGSPEAK && (now - lastThingSpeakTime >= TS_INTERVAL_MS || lastThingSpeakTime == 0)) {
      lastThingSpeakTime = now;
      sendToThingSpeak(t, h, soilPct, lightPct, pumpState);
    }

    // Optional Solar Deep Sleep (only sleep if pump is OFF)
    if (ENABLE_DEEP_SLEEP && !pumpState) {
      Serial.printf("[POWER] Entering deep sleep for %d min...\n", SLEEP_MINUTES);
      delay(200);
      esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_MINUTES * 60ULL * 1000000ULL);
      esp_deep_sleep_start();
    }
  }
}