#include "env_sensor.h"

EnvSensor::EnvSensor(uint8_t i2c_addr)
    : _addr(i2c_addr), _initialized(false),
      _pressure_baseline_hpa(1013.25f), _pressure_ema(0.0f), _ema_alpha(0.1f) {}

bool EnvSensor::init(TwoWire *wire) {
    if (!_bme.begin(_addr, wire)) {
        Serial.printf("[EnvSensor] BME280 not found at 0x%02X\n", _addr);
        return false;
    }

    // Configure for weather monitoring: low power, low noise
    _bme.setSampling(
        Adafruit_BME280::MODE_FORCED,
        Adafruit_BME280::SAMPLING_X2,   // temperature
        Adafruit_BME280::SAMPLING_X16,  // pressure (high oversampling for accuracy)
        Adafruit_BME280::SAMPLING_X1,   // humidity
        Adafruit_BME280::FILTER_X4,
        Adafruit_BME280::STANDBY_MS_500
    );

    _initialized = true;
    calibrate_baseline();
    Serial.println("[EnvSensor] BME280 initialized");
    return true;
}

void EnvSensor::calibrate_baseline() {
    if (!_initialized) return;

    // Average 10 readings for stable baseline
    float sum = 0;
    for (int i = 0; i < 10; i++) {
        _bme.takeForcedMeasurement();
        sum += _bme.readPressure() / 100.0f;
        delay(100);
    }
    _pressure_baseline_hpa = sum / 10.0f;
    _pressure_ema = _pressure_baseline_hpa;
    Serial.printf("[EnvSensor] Pressure baseline: %.2f hPa\n", _pressure_baseline_hpa);
}

EnvReading EnvSensor::read() {
    EnvReading reading;
    reading.timestamp_ms = millis();

    if (!_initialized) {
        reading.valid = false;
        return reading;
    }

    _bme.takeForcedMeasurement();

    reading.temperature_c = _bme.readTemperature();
    reading.humidity_pct = _bme.readHumidity();
    reading.pressure_hpa = _bme.readPressure() / 100.0f;

    // Update EMA and compute delta from baseline
    _pressure_ema = _ema_alpha * reading.pressure_hpa + (1.0f - _ema_alpha) * _pressure_ema;
    reading.pressure_delta_hpa = _pressure_ema - _pressure_baseline_hpa;

    reading.valid = true;
    return reading;
}
