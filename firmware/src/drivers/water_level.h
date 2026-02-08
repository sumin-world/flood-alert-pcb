#ifndef WATER_LEVEL_H
#define WATER_LEVEL_H

#include <Arduino.h>

// HC-SR04 ultrasonic sensor for water level measurement.
// Measures distance from sensor (mounted above) to water surface.
// Water level = mount_height - measured_distance.

#define SPEED_OF_SOUND_CM_US 0.0343f  // cm per microsecond at 20C
#define MEASUREMENT_TIMEOUT_US 30000  // ~5m max range
#define MEDIAN_FILTER_SIZE 5

struct WaterLevelReading {
    float distance_cm;      // Raw distance to water surface
    float water_level_cm;   // Computed water level from ground
    bool valid;
    unsigned long timestamp_ms;
};

class WaterLevelSensor {
public:
    WaterLevelSensor(uint8_t trig_pin, uint8_t echo_pin, float mount_height_cm);
    void init();
    WaterLevelReading read();
    void set_mount_height(float height_cm);
    float get_mount_height() const;

private:
    uint8_t _trig_pin;
    uint8_t _echo_pin;
    float _mount_height_cm;
    float _history[MEDIAN_FILTER_SIZE];
    uint8_t _history_idx;
    bool _history_full;

    float measure_distance_cm();
    float median_filter(float new_value);
};

#endif
