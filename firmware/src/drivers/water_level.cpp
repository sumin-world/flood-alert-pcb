#include "water_level.h"

WaterLevelSensor::WaterLevelSensor(uint8_t trig_pin, uint8_t echo_pin, float mount_height_cm)
    : _trig_pin(trig_pin), _echo_pin(echo_pin), _mount_height_cm(mount_height_cm),
      _history_idx(0), _history_full(false) {
    memset(_history, 0, sizeof(_history));
}

void WaterLevelSensor::init() {
    pinMode(_trig_pin, OUTPUT);
    pinMode(_echo_pin, INPUT);
    digitalWrite(_trig_pin, LOW);
    Serial.printf("[WaterLevel] Initialized (trig=%d, echo=%d, mount=%.1fcm)\n",
                  _trig_pin, _echo_pin, _mount_height_cm);
}

float WaterLevelSensor::measure_distance_cm() {
    // Send 10us trigger pulse
    digitalWrite(_trig_pin, LOW);
    delayMicroseconds(2);
    digitalWrite(_trig_pin, HIGH);
    delayMicroseconds(10);
    digitalWrite(_trig_pin, LOW);

    // Measure echo duration
    unsigned long duration = pulseIn(_echo_pin, HIGH, MEASUREMENT_TIMEOUT_US);
    if (duration == 0) {
        return -1.0f;  // Timeout / no echo
    }

    // Convert round-trip time to one-way distance
    float distance = (duration * SPEED_OF_SOUND_CM_US) / 2.0f;
    return distance;
}

float WaterLevelSensor::median_filter(float new_value) {
    _history[_history_idx] = new_value;
    _history_idx = (_history_idx + 1) % MEDIAN_FILTER_SIZE;
    if (_history_idx == 0) _history_full = true;

    uint8_t count = _history_full ? MEDIAN_FILTER_SIZE : _history_idx;
    if (count == 0) return new_value;

    // Partial sort to find median (insertion sort on small array)
    float sorted[MEDIAN_FILTER_SIZE];
    memcpy(sorted, _history, sizeof(float) * count);
    for (uint8_t i = 1; i < count; i++) {
        float key = sorted[i];
        int8_t j = i - 1;
        while (j >= 0 && sorted[j] > key) {
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = key;
    }
    return sorted[count / 2];
}

WaterLevelReading WaterLevelSensor::read() {
    WaterLevelReading reading;
    reading.timestamp_ms = millis();

    float raw_distance = measure_distance_cm();
    if (raw_distance < 0 || raw_distance > _mount_height_cm + 10.0f) {
        reading.valid = false;
        reading.distance_cm = -1.0f;
        reading.water_level_cm = 0.0f;
        return reading;
    }

    float filtered = median_filter(raw_distance);
    reading.distance_cm = filtered;
    reading.water_level_cm = _mount_height_cm - filtered;
    if (reading.water_level_cm < 0) reading.water_level_cm = 0;
    reading.valid = true;

    return reading;
}

void WaterLevelSensor::set_mount_height(float height_cm) {
    _mount_height_cm = height_cm;
}

float WaterLevelSensor::get_mount_height() const {
    return _mount_height_cm;
}
