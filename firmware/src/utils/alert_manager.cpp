#include "alert_manager.h"

static const AlertThresholds DEFAULT_THRESHOLDS = {
    .water_watch_cm          = 5.0f,
    .water_warning_cm        = 15.0f,
    .water_critical_cm       = 30.0f,
    .water_rise_rate_cm_min  = 2.0f,
    .pressure_drop_watch_hpa = -3.0f,
    .pressure_drop_warn_hpa  = -6.0f,
};

AlertManager::AlertManager()
    : _current_level(ALERT_NONE), _prev_water_level(0.0f), _prev_water_time_ms(0) {
    _thresholds = DEFAULT_THRESHOLDS;
}

void AlertManager::set_thresholds(const AlertThresholds &thresholds) {
    _thresholds = thresholds;
    Serial.printf("[Alert] Thresholds updated: watch=%.1f warn=%.1f crit=%.1f cm\n",
                  thresholds.water_watch_cm, thresholds.water_warning_cm,
                  thresholds.water_critical_cm);
}

const AlertThresholds& AlertManager::get_thresholds() const {
    return _thresholds;
}

float AlertManager::compute_rise_rate(float current_cm, unsigned long current_ms) {
    if (_prev_water_time_ms == 0) {
        _prev_water_level = current_cm;
        _prev_water_time_ms = current_ms;
        return 0.0f;
    }

    unsigned long dt_ms = current_ms - _prev_water_time_ms;
    if (dt_ms == 0) return 0.0f;

    float dt_min = dt_ms / 60000.0f;
    float rate = (current_cm - _prev_water_level) / dt_min;

    _prev_water_level = current_cm;
    _prev_water_time_ms = current_ms;

    return rate;
}

AlertState AlertManager::evaluate(const WaterLevelReading &water, const EnvReading &env) {
    AlertState state;
    state.prev_level = _current_level;
    state.triggered_at_ms = millis();

    if (!water.valid) {
        // Sensor failure: maintain current level but flag it
        state.level = _current_level;
        state.water_level_cm = -1.0f;
        state.water_rise_rate_cm_min = 0.0f;
        state.pressure_delta_hpa = env.valid ? env.pressure_delta_hpa : 0.0f;
        state.escalated = false;
        return state;
    }

    state.water_level_cm = water.water_level_cm;
    state.water_rise_rate_cm_min = compute_rise_rate(water.water_level_cm, water.timestamp_ms);
    state.pressure_delta_hpa = env.valid ? env.pressure_delta_hpa : 0.0f;

    // Determine alert level: water level thresholds take priority,
    // then rate of rise, then barometric pressure as supplementary signal.
    AlertLevel new_level = ALERT_NONE;

    // Water level absolute thresholds
    if (water.water_level_cm >= _thresholds.water_critical_cm) {
        new_level = ALERT_CRITICAL;
    } else if (water.water_level_cm >= _thresholds.water_warning_cm) {
        new_level = ALERT_WARNING;
    } else if (water.water_level_cm >= _thresholds.water_watch_cm) {
        new_level = ALERT_WATCH;
    }

    // Rate of rise can escalate by one level
    if (state.water_rise_rate_cm_min >= _thresholds.water_rise_rate_cm_min) {
        if (new_level < ALERT_WARNING) {
            new_level = ALERT_WARNING;
        }
    }

    // Barometric pressure drop as supplementary escalation
    if (env.valid && state.pressure_delta_hpa <= _thresholds.pressure_drop_warn_hpa) {
        if (new_level < ALERT_WARNING) new_level = ALERT_WARNING;
    } else if (env.valid && state.pressure_delta_hpa <= _thresholds.pressure_drop_watch_hpa) {
        if (new_level < ALERT_WATCH) new_level = ALERT_WATCH;
    }

    // Hysteresis: do not downgrade level unless water is clearly below threshold
    // with a 20% margin to prevent oscillation.
    if (new_level < _current_level) {
        float margin = 0.8f;
        bool clear = false;
        switch (_current_level) {
            case ALERT_CRITICAL:
                clear = water.water_level_cm < _thresholds.water_critical_cm * margin;
                break;
            case ALERT_WARNING:
                clear = water.water_level_cm < _thresholds.water_warning_cm * margin;
                break;
            case ALERT_WATCH:
                clear = water.water_level_cm < _thresholds.water_watch_cm * margin;
                break;
            default:
                clear = true;
                break;
        }
        if (!clear) {
            new_level = _current_level;
        }
    }

    state.level = new_level;
    state.escalated = (new_level > _current_level);
    _current_level = new_level;

    return state;
}

const char* AlertManager::level_to_string(AlertLevel level) {
    switch (level) {
        case ALERT_NONE:     return "NONE";
        case ALERT_WATCH:    return "WATCH";
        case ALERT_WARNING:  return "WARNING";
        case ALERT_CRITICAL: return "CRITICAL";
        default:             return "UNKNOWN";
    }
}
