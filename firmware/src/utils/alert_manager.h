#ifndef ALERT_MANAGER_H
#define ALERT_MANAGER_H

#include <Arduino.h>
#include "drivers/water_level.h"
#include "drivers/env_sensor.h"

// Alert levels based on combined sensor analysis
enum AlertLevel : uint8_t {
    ALERT_NONE     = 0,  // Normal conditions
    ALERT_WATCH    = 1,  // Elevated water + pressure drop detected
    ALERT_WARNING  = 2,  // Rapid water rise or significant pressure drop
    ALERT_CRITICAL = 3,  // Imminent flood risk, evacuate
};

// Thresholds (configurable at runtime via MQTT)
struct AlertThresholds {
    float water_watch_cm;          // Water level to trigger WATCH
    float water_warning_cm;        // Water level to trigger WARNING
    float water_critical_cm;       // Water level to trigger CRITICAL
    float water_rise_rate_cm_min;  // Rate of rise for WARNING
    float pressure_drop_watch_hpa; // Pressure drop for WATCH
    float pressure_drop_warn_hpa;  // Pressure drop for WARNING
};

struct AlertState {
    AlertLevel level;
    AlertLevel prev_level;
    float water_level_cm;
    float water_rise_rate_cm_min;
    float pressure_delta_hpa;
    unsigned long triggered_at_ms;
    bool escalated;  // True if level increased since last check
};

class AlertManager {
public:
    AlertManager();
    void set_thresholds(const AlertThresholds &thresholds);
    AlertState evaluate(const WaterLevelReading &water, const EnvReading &env);
    const AlertThresholds& get_thresholds() const;
    static const char* level_to_string(AlertLevel level);

private:
    AlertThresholds _thresholds;
    AlertLevel _current_level;
    float _prev_water_level;
    unsigned long _prev_water_time_ms;

    float compute_rise_rate(float current_cm, unsigned long current_ms);
};

#endif
