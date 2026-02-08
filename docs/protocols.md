# Communication Protocols Reference

## I2C Bus

- **Clock**: 400kHz (Fast Mode)
- **SDA**: GPIO 21
- **SCL**: GPIO 22
- **Pull-ups**: 4.7k to 3.3V (external, on PCB)

### Devices on I2C

| Address | Device | Purpose |
|---------|--------|---------|
| 0x76 | BME280 | Temperature, humidity, pressure |
| 0x70 | TCA9548A | I2C multiplexer (NaviBlock only) |

### BME280 Register Access Pattern

```
Write: [START] [0x76 << 1 | 0] [REG_ADDR] [DATA] [STOP]
Read:  [START] [0x76 << 1 | 0] [REG_ADDR] [RESTART] [0x76 << 1 | 1] [DATA...] [STOP]
```

## SPI Bus

- **MOSI**: GPIO 23
- **MISO**: GPIO 19
- **SCK**: GPIO 18
- **Mode**: SPI Mode 0 (CPOL=0, CPHA=0)
- **Clock**: 4MHz

### Devices on SPI

| CS Pin | Device | Purpose |
|--------|--------|---------|
| GPIO 5 | MFRC522 | NFC tag reader |

## UART

- **Baud**: 115200
- **TX**: GPIO 1 (USB-UART bridge)
- **RX**: GPIO 3 (USB-UART bridge)
- **Format**: 8N1

Used for debug output and firmware flashing via USB.

## MQTT Topics

All topics follow the pattern: `crabs-ark/{device_id}/{type}`

| Topic | Direction | QoS | Retained | Payload |
|-------|-----------|-----|----------|---------|
| `crabs-ark/{id}/telemetry` | Device -> Server | 0 | No | Sensor readings JSON |
| `crabs-ark/{id}/alert` | Device -> Server | 1 | Yes | Alert state JSON |
| `crabs-ark/{id}/config` | Server -> Device | 1 | Yes | Threshold config JSON |
| `crabs-ark/{id}/status` | Device -> Server | 0 | No | Health/heartbeat JSON |

### Telemetry Payload

```json
{
  "device": "unit-001",
  "ts": 123456789,
  "water": {
    "level_cm": 12.3,
    "distance_cm": 87.7,
    "valid": true
  },
  "env": {
    "temp_c": 25.3,
    "humidity_pct": 78.2,
    "pressure_hpa": 1008.5,
    "pressure_delta_hpa": -2.1,
    "valid": true
  }
}
```

### Alert Payload

```json
{
  "device": "unit-001",
  "level": "WARNING",
  "prev_level": "WATCH",
  "water_cm": 16.2,
  "rise_rate_cm_min": 2.3,
  "pressure_delta_hpa": -4.5,
  "escalated": true,
  "ts": 123456789
}
```

### Config Payload

```json
{
  "water_watch_cm": 5.0,
  "water_warning_cm": 15.0,
  "water_critical_cm": 30.0,
  "water_rise_rate_cm_min": 2.0,
  "pressure_drop_watch_hpa": -3.0,
  "pressure_drop_warn_hpa": -6.0
}
```
