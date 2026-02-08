#ifndef ENV_SENSOR_H
#define ENV_SENSOR_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BME280.h>

struct EnvReading {
    float temperature_c;
    float humidity_pct;
    float pressure_hpa;
    float pressure_delta_hpa;  // Change from baseline (rapid drop = storm indicator)
    bool valid;
    unsigned long timestamp_ms;
};

class EnvSensor {
public:
    EnvSensor(uint8_t i2c_addr = 0x76);
    bool init(TwoWire *wire = &Wire);
    EnvReading read();
    void calibrate_baseline();

private:
    Adafruit_BME280 _bme;
    uint8_t _addr;
    bool _initialized;
    float _pressure_baseline_hpa;

    // Exponential moving average for pressure trend detection
    float _pressure_ema;
    float _ema_alpha;
};

#endif
