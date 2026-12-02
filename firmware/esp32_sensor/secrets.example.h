#pragma once
// Copy to secrets.h locally; never commit real Wi-Fi/MQTT credentials.
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* mqtt_server = "YOUR_BROKER_LAN_IP";
const int mqtt_port = 1884;
// Must match the admin-provisioned ID; username = clientId = DEVICE_ID.
// Change this one macro to update the ID and all five topic strings together.
#define NODO_DEVICE_ID "hw-climate-01"
const char* DEVICE_ID = NODO_DEVICE_ID;
const char* DEVICE_TOKEN = "YOUR_NODE_MQTT_PASSWORD";
const char* TOPIC_TELEMETRY = "smartroom/" NODO_DEVICE_ID "/telemetry";
const char* TOPIC_COMMAND = "smartroom/" NODO_DEVICE_ID "/command";
const char* TOPIC_CONFIG = "smartroom/" NODO_DEVICE_ID "/config";
const char* TOPIC_STATUS = "smartroom/" NODO_DEVICE_ID "/status";
const char* TOPIC_ACK = "smartroom/" NODO_DEVICE_ID "/ack";
