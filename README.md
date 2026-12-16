# IoT-Enabled Smart Agriculture Monitoring & Automated Irrigation System

An end-to-end edge-to-cloud precision agriculture platform built on **ESP32**, **MQTT**, **Node-RED**, **Open-Meteo Weather API**, **ThingSpeak (MATLAB Predictive Analytics)**, **InfluxDB v2**, and **Grafana**.



#folder structure 
smart-agriculture-iot/
├── .gitignore
├── LICENSE
├── README.md
├── firmware/
│   └── esp32_smart_farm/
│       ├── config.h
│       └── esp32_smart_farm.ino
├── nodered/
│   └── smart_farm_flows.json
└── cloud/
    ├── .env.example
    ├── docker-compose.yml
    ├── grafana_dashboard.json
    ├── mosquitto.conf
    └── thingspeak_predictive.m




## Key Features
- **Real-Time Multi-Sensor Telemetry:** Soil moisture (capacitive), air temperature & humidity (DHT22), and ambient light intensity (LDR).
- **Fail-Safe Edge Automation:** Local hysteresis (`35%–55%`) + 30-second max pump runtime watchdog if Wi-Fi disconnects.
- **Weather-Aware Irrigation:** Node-RED polls Open-Meteo (zero API key required) to skip watering when rain is forecasted.
- **Predictive Analytics:** ThingSpeak MATLAB script computes dry-down regression to estimate hours until next irrigation.
- **Observability & Alerts:** InfluxDB v2 + Grafana 24h trends, pump timeline, daily water metering, and threshold alerting.

## Repository Structure
```text
smart-agriculture-iot/
├── .gitignore
├── README.md
├── firmware/
│   └── esp32_smart_farm/
│       ├── config.h
│       └── esp32_smart_farm.ino
├── nodered/
│   └── smart_farm_flows.json
└── cloud/
    ├── .env.example
    ├── docker-compose.yml
    ├── grafana_dashboard.json
    ├── mosquitto.conf
    └── thingspeak_predictive.m
```


- 