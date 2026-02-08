#include "mqtt_comm.h"

MqttComm *MqttComm::_instance = nullptr;

MqttComm::MqttComm(const char *broker, uint16_t port, const char *device_id)
    : _mqtt(_wifi_client), _broker(broker), _port(port), _config_callback(nullptr) {
    strncpy(_device_id, device_id, sizeof(_device_id) - 1);
    _instance = this;
}

bool MqttComm::init(const char *wifi_ssid, const char *wifi_pass) {
    Serial.printf("[MQTT] Connecting to WiFi: %s\n", wifi_ssid);
    WiFi.begin(wifi_ssid, wifi_pass);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("\n[MQTT] WiFi connection failed");
        return false;
    }

    Serial.printf("\n[MQTT] WiFi connected, IP: %s\n", WiFi.localIP().toString().c_str());
    _mqtt.setServer(_broker, _port);
    _mqtt.setCallback(mqtt_callback_static);
    _mqtt.setBufferSize(1024);

    return connect();
}

bool MqttComm::connect() {
    char client_id[48];
    snprintf(client_id, sizeof(client_id), "crabs-ark-%s", _device_id);

    Serial.printf("[MQTT] Connecting to %s:%d as %s\n", _broker, _port, client_id);
    if (!_mqtt.connect(client_id)) {
        Serial.printf("[MQTT] Connection failed, rc=%d\n", _mqtt.state());
        return false;
    }

    // Subscribe to config topic
    snprintf(_topic_buf, sizeof(_topic_buf), MQTT_TOPIC_CONFIG, _device_id);
    _mqtt.subscribe(_topic_buf);
    Serial.printf("[MQTT] Subscribed to %s\n", _topic_buf);

    return true;
}

void MqttComm::loop() {
    if (!_mqtt.connected()) {
        connect();
    }
    _mqtt.loop();
}

bool MqttComm::publish_telemetry(const WaterLevelReading &water, const EnvReading &env) {
    StaticJsonDocument<384> doc;
    doc["device"] = _device_id;
    doc["ts"] = millis();

    JsonObject w = doc.createNestedObject("water");
    w["level_cm"] = water.valid ? water.water_level_cm : -1;
    w["distance_cm"] = water.valid ? water.distance_cm : -1;
    w["valid"] = water.valid;

    JsonObject e = doc.createNestedObject("env");
    e["temp_c"] = env.valid ? env.temperature_c : -1;
    e["humidity_pct"] = env.valid ? env.humidity_pct : -1;
    e["pressure_hpa"] = env.valid ? env.pressure_hpa : -1;
    e["pressure_delta_hpa"] = env.valid ? env.pressure_delta_hpa : 0;
    e["valid"] = env.valid;

    char buf[512];
    serializeJson(doc, buf, sizeof(buf));

    snprintf(_topic_buf, sizeof(_topic_buf), MQTT_TOPIC_TELEMETRY, _device_id);
    return _mqtt.publish(_topic_buf, buf);
}

bool MqttComm::publish_alert(const AlertState &state) {
    StaticJsonDocument<256> doc;
    doc["device"] = _device_id;
    doc["level"] = AlertManager::level_to_string(state.level);
    doc["prev_level"] = AlertManager::level_to_string(state.prev_level);
    doc["water_cm"] = state.water_level_cm;
    doc["rise_rate_cm_min"] = state.water_rise_rate_cm_min;
    doc["pressure_delta_hpa"] = state.pressure_delta_hpa;
    doc["escalated"] = state.escalated;
    doc["ts"] = state.triggered_at_ms;

    char buf[384];
    serializeJson(doc, buf, sizeof(buf));

    snprintf(_topic_buf, sizeof(_topic_buf), MQTT_TOPIC_ALERT, _device_id);
    return _mqtt.publish(_topic_buf, buf, true);  // Retained message
}

bool MqttComm::publish_status(uint32_t uptime_s, float free_heap_kb) {
    StaticJsonDocument<128> doc;
    doc["device"] = _device_id;
    doc["uptime_s"] = uptime_s;
    doc["heap_kb"] = free_heap_kb;
    doc["wifi_rssi"] = WiFi.RSSI();

    char buf[192];
    serializeJson(doc, buf, sizeof(buf));

    snprintf(_topic_buf, sizeof(_topic_buf), MQTT_TOPIC_STATUS, _device_id);
    return _mqtt.publish(_topic_buf, buf);
}

void MqttComm::set_config_callback(void (*callback)(const AlertThresholds &)) {
    _config_callback = callback;
}

void MqttComm::mqtt_callback_static(char *topic, byte *payload, unsigned int length) {
    if (_instance) {
        _instance->handle_config(payload, length);
    }
}

void MqttComm::handle_config(byte *payload, unsigned int length) {
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
        Serial.printf("[MQTT] Config parse error: %s\n", err.c_str());
        return;
    }

    AlertThresholds t;
    t.water_watch_cm          = doc["water_watch_cm"] | 5.0f;
    t.water_warning_cm        = doc["water_warning_cm"] | 15.0f;
    t.water_critical_cm       = doc["water_critical_cm"] | 30.0f;
    t.water_rise_rate_cm_min  = doc["water_rise_rate_cm_min"] | 2.0f;
    t.pressure_drop_watch_hpa = doc["pressure_drop_watch_hpa"] | -3.0f;
    t.pressure_drop_warn_hpa  = doc["pressure_drop_warn_hpa"] | -6.0f;

    Serial.println("[MQTT] Received config update");
    if (_config_callback) {
        _config_callback(t);
    }
}
