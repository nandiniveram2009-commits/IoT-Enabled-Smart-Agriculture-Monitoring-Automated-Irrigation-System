#ifndef CONFIG_H
#define CONFIG_H

// ---------------- Wi-Fi Credentials ----------------
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

// ---------------- MQTT Broker Settings -------------
// Public test broker: "broker.hivemq.com"
// Or use your local Docker Mosquitto LAN IP (e.g., "192.168.1.50")
#define MQTT_SERVER     "broker.hivemq.com"
#define MQTT_PORT       1883

#define TOPIC_DATA      "farm/node1/data"
#define TOPIC_STATUS    "farm/node1/status"
#define TOPIC_CMD       "farm/node1/cmd"

// ---------------- Hardware Pin Mapping -------------
#define DHTPIN          4       // Digital + 10k pull-up to 3.3V
#define DHTTYPE         DHT22
#define SOIL_PIN        34      // ADC1_CH6 (Capacitive Soil Moisture)
#define LDR_PIN         35      // ADC1_CH7 (LDR Voltage Divider)
#define RELAY_PIN       25      // Safe GPIO -> Optocoupled Relay IN

// Set true for Active-LOW relay modules, false for Active-HIGH
#define RELAY_ACTIVE_LOW true

// ---------------- Calibration & Rules --------------
// Calibrate via Serial Monitor: dry air vs. submerged probe blade
#define SOIL_DRY_ADC     2900   // 0% reference
#define SOIL_WET_ADC     1250   // 100% reference

#define MOISTURE_ON_PCT  35     // Pump ON below 35%
#define MOISTURE_OFF_PCT 55     // Pump OFF above 55% (Hysteresis)

// ---------------- Timing & Failsafes ---------------
#define PUBLISH_INTERVAL_MS   5000UL    // Telemetry every 5 sec
#define MAX_PUMP_RUNTIME_MS   30000UL   // Local failsafe max 30s continuous run

// ---------------- Optional: ThingSpeak -------------
#define ENABLE_THINGSPEAK     false
#define TS_WRITE_API_KEY      "YOUR_THINGSPEAK_WRITE_KEY"
#define TS_INTERVAL_MS        20000UL   // >= 15s required by ThingSpeak free tier

// ---------------- Optional: Solar Deep Sleep -------
#define ENABLE_DEEP_SLEEP     false
#define SLEEP_MINUTES         15

#endif