#include <Arduino.h>
#include "drivers/water_level.h"
#include "drivers/env_sensor.h"
#include "utils/alert_manager.h"
#include "utils/mqtt_comm.h"

// --- Pin Definitions ---
#define WATER_TRIG_PIN  26
#define WATER_ECHO_PIN  27
#define I2C_SDA_PIN     21
#define I2C_SCL_PIN     22
#define BUZZER_PIN      25
#define LED_RED_PIN     16
#define LED_YELLOW_PIN  17
#define LED_GREEN_PIN   18

// --- Configuration ---
#define WATER_SENSOR_MOUNT_HEIGHT_CM  100.0f  // Sensor mounted 1m above ground
#define DEVICE_ID                     "unit-001"
#define TELEMETRY_INTERVAL_MS         5000    // 5s between telemetry publishes
#define SENSOR_READ_INTERVAL_MS       1000    // 1s between sensor reads
#define STATUS_INTERVAL_MS            60000   // 1min between status heartbeats

// --- WiFi/MQTT (override via build flags or hardcode for testing) ---
#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASS
#define WIFI_PASS ""
#endif
#ifndef MQTT_BROKER
#define MQTT_BROKER ""
#endif

// --- Global Objects ---
WaterLevelSensor water_sensor(WATER_TRIG_PIN, WATER_ECHO_PIN, WATER_SENSOR_MOUNT_HEIGHT_CM);
EnvSensor env_sensor;
AlertManager alert_mgr;
MqttComm mqtt(MQTT_BROKER, 1883, DEVICE_ID);

// --- Timing ---
unsigned long last_sensor_read_ms = 0;
unsigned long last_telemetry_ms = 0;
unsigned long last_status_ms = 0;

// --- Latest Readings ---
WaterLevelReading latest_water;
EnvReading latest_env;
AlertState latest_alert;

// --- Alert Feedback ---
void update_leds(AlertLevel level) {
    digitalWrite(LED_GREEN_PIN,  level == ALERT_NONE);
    digitalWrite(LED_YELLOW_PIN, level == ALERT_WATCH || level == ALERT_WARNING);
    digitalWrite(LED_RED_PIN,    level == ALERT_WARNING || level == ALERT_CRITICAL);
}

void buzzer_pattern(AlertLevel level) {
    switch (level) {
        case ALERT_WATCH:
            tone(BUZZER_PIN, 800, 200);
            break;
        case ALERT_WARNING:
            for (int i = 0; i < 3; i++) {
                tone(BUZZER_PIN, 1200, 150);
                delay(200);
            }
            break;
        case ALERT_CRITICAL:
            for (int i = 0; i < 5; i++) {
                tone(BUZZER_PIN, 2000, 100);
                delay(120);
                tone(BUZZER_PIN, 1500, 100);
                delay(120);
            }
            break;
        default:
            noTone(BUZZER_PIN);
            break;
    }
}

// --- Config Callback ---
void on_config_update(const AlertThresholds &thresholds) {
    alert_mgr.set_thresholds(thresholds);
}

// --- Setup ---
void setup() {
    Serial.begin(115200);
    Serial.println("\n[Crab's Ark] Flood Warning System v1.0");
    Serial.printf("[Crab's Ark] Device: %s\n", DEVICE_ID);

    // GPIO
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(LED_RED_PIN, OUTPUT);
    pinMode(LED_YELLOW_PIN, OUTPUT);
    pinMode(LED_GREEN_PIN, OUTPUT);

    // I2C
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.setClock(400000);

    // Sensors
    water_sensor.init();
    if (!env_sensor.init(&Wire)) {
        Serial.println("[Crab's Ark] WARNING: BME280 init failed, continuing without env data");
    }

    // MQTT
    mqtt.set_config_callback(on_config_update);
    if (strlen(WIFI_SSID) > 0 && strlen(MQTT_BROKER) > 0) {
        if (!mqtt.init(WIFI_SSID, WIFI_PASS)) {
            Serial.println("[Crab's Ark] WARNING: MQTT init failed, running in offline mode");
        }
    } else {
        Serial.println("[Crab's Ark] No WiFi/MQTT configured, running in offline mode");
    }

    // Initial state
    update_leds(ALERT_NONE);
    Serial.println("[Crab's Ark] System ready\n");
}

// --- Main Loop ---
void loop() {
    unsigned long now = millis();
    mqtt.loop();

    // --- Sensor Reading ---
    if (now - last_sensor_read_ms >= SENSOR_READ_INTERVAL_MS) {
        last_sensor_read_ms = now;

        latest_water = water_sensor.read();
        latest_env = env_sensor.read();
        latest_alert = alert_mgr.evaluate(latest_water, latest_env);

        // Console output
        Serial.printf("[Sensor] Water: %.1f cm | Temp: %.1fC | Humidity: %.1f%% | "
                      "Pressure: %.1f hPa (delta: %.2f) | Alert: %s\n",
                      latest_water.water_level_cm,
                      latest_env.temperature_c,
                      latest_env.humidity_pct,
                      latest_env.pressure_hpa,
                      latest_env.pressure_delta_hpa,
                      AlertManager::level_to_string(latest_alert.level));

        // Update physical indicators
        update_leds(latest_alert.level);

        // Buzzer on escalation only (avoid continuous noise)
        if (latest_alert.escalated) {
            Serial.printf("[Alert] ESCALATED: %s -> %s\n",
                          AlertManager::level_to_string(latest_alert.prev_level),
                          AlertManager::level_to_string(latest_alert.level));
            buzzer_pattern(latest_alert.level);

            // Publish alert immediately on escalation
            mqtt.publish_alert(latest_alert);
        }
    }

    // --- Telemetry ---
    if (now - last_telemetry_ms >= TELEMETRY_INTERVAL_MS) {
        last_telemetry_ms = now;
        mqtt.publish_telemetry(latest_water, latest_env);
    }

    // --- Heartbeat ---
    if (now - last_status_ms >= STATUS_INTERVAL_MS) {
        last_status_ms = now;
        uint32_t uptime_s = now / 1000;
        float heap_kb = ESP.getFreeHeap() / 1024.0f;
        mqtt.publish_status(uptime_s, heap_kb);
    }
}
