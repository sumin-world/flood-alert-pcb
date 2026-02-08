#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "utils/alert_manager.h"
#include "drivers/water_level.h"
#include "drivers/env_sensor.h"

// MQTT topic structure:
//   crabs-ark/{device_id}/telemetry   - Periodic sensor readings
//   crabs-ark/{device_id}/alert       - Alert state changes
//   crabs-ark/{device_id}/config      - Incoming threshold configuration
//   crabs-ark/{device_id}/status      - Device health/heartbeat

#define MQTT_TOPIC_TELEMETRY "crabs-ark/%s/telemetry"
#define MQTT_TOPIC_ALERT     "crabs-ark/%s/alert"
#define MQTT_TOPIC_CONFIG    "crabs-ark/%s/config"
#define MQTT_TOPIC_STATUS    "crabs-ark/%s/status"

class MqttComm {
public:
    MqttComm(const char *broker, uint16_t port, const char *device_id);
    bool init(const char *wifi_ssid, const char *wifi_pass);
    bool connect();
    void loop();
    bool publish_telemetry(const WaterLevelReading &water, const EnvReading &env);
    bool publish_alert(const AlertState &state);
    bool publish_status(uint32_t uptime_s, float free_heap_kb);
    void set_config_callback(void (*callback)(const AlertThresholds &thresholds));

private:
    WiFiClient _wifi_client;
    PubSubClient _mqtt;
    const char *_broker;
    uint16_t _port;
    char _device_id[32];
    char _topic_buf[128];
    void (*_config_callback)(const AlertThresholds &thresholds);

    static void mqtt_callback_static(char *topic, byte *payload, unsigned int length);
    void handle_config(byte *payload, unsigned int length);

    static MqttComm *_instance;  // For static callback routing
};

#endif
