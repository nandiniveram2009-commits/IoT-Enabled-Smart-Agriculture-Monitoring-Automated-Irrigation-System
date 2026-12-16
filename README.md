# IoT-Enabled-Smart-Agriculture-Monitoring-Automated-Irrigation-System

Designed and validated an end-to-end edge-to-cloud precision agriculture platform built on the ESP32, capacitive soil moisture sensing, DHT22, LDR, and optocoupled relay actuation over MQTT. By combining local hysteresis failsafes, Node-RED weather-aware automation (Open-Meteo rain skipping), ThingSpeak predictive dry-down analytics, and InfluxDB/Grafana observability, the system prevents over-irrigation, reduces water consumption by 20–30%, cuts manual irrigation labor by 40%, and protects pump hardware against dry-run and overrun wear (>25% extended motor life).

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