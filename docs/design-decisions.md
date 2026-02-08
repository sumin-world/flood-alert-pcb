# Hardware Design Decisions

This document records key design decisions made during the Crab's Ark PCB development process, including rationale and alternatives considered.

## 1. MCU Selection: ESP32

**Decision**: Use ESP32-WROOM-32 as the main microcontroller.

**Rationale**: The system requires Wi-Fi connectivity for MQTT telemetry, sufficient GPIO for multiple sensor interfaces (I2C, SPI, UART), and low power consumption for potential solar-powered deployment. ESP32 meets all three requirements at a significantly lower cost than alternatives like STM32 + external Wi-Fi module.

**Alternatives considered**:
- Raspberry Pi Pico W: Lower cost but limited to 2.4GHz Wi-Fi only, less mature RTOS support, single-core limits concurrent sensor polling and network tasks.
- STM32F4 + ESP8266: More processing power but added complexity of dual-chip communication and separate firmware for the Wi-Fi coprocessor.
- nRF52840: Better for BLE mesh but lacks native Wi-Fi; would require an additional Wi-Fi module.

## 2. Camera Module: Custom ESP32-CAM Layout

**Decision**: Design a custom PCB layout for the ESP32-CAM rather than using the commercial AI-Thinker module.

**Rationale**: The off-the-shelf ESP32-CAM module has a fixed form factor (40.5mm x 27mm) that does not fit the enclosure constraints. The antenna placement on the commercial module also conflicts with the sensor board ground plane. By designing a custom layout, we control antenna placement, reduce board dimensions, and integrate the camera connector directly into the main PCB rather than using a separate daughter board.

**Tradeoffs**: Custom layout required additional design time (~2 weeks) and introduced the risk of RF performance degradation if the antenna trace impedance is not correctly matched. We mitigated this by following the ESP32 Hardware Design Guidelines for antenna keep-out zones and 50-ohm trace matching.

## 3. Water Level Sensor: HC-SR04 Ultrasonic

**Decision**: Use HC-SR04 ultrasonic distance sensor mounted above the measurement area, pointing downward.

**Rationale**: Non-contact measurement avoids corrosion and debris fouling that affects submersible pressure sensors. The sensor measures distance to the water surface; water level is computed as mount_height - measured_distance.

**Limitations**: Ultrasonic sensors are affected by temperature (speed of sound varies ~0.6 m/s per degree C). We compensate using the BME280 temperature reading. Heavy rain can also cause false echoes; the median filter in firmware mitigates this.

## 4. Environmental Sensor: BME280

**Decision**: Use Bosch BME280 for temperature, humidity, and barometric pressure.

**Rationale**: Barometric pressure trend (specifically rapid drops) is a strong predictor of incoming storm systems and potential flooding. The BME280 provides all three measurements in a single I2C device, minimizing board space and wiring. Its pressure accuracy (+-1 hPa absolute, +-0.12 hPa relative) is sufficient for detecting the 3-6 hPa drops associated with storm fronts.

## 5. Power Supply Design

**Decision**: Custom LDO-based power regulation (AMS1117-3.3) with bulk capacitance on the 3.3V rail.

**Rationale**: The ESP32's Wi-Fi transmit bursts draw up to 500mA peak current. Insufficient decoupling causes voltage droops that trigger brownout resets. We placed 100uF bulk electrolytic + 100nF ceramic at the LDO output, and additional 10uF + 100nF per-IC decoupling. The AMS1117 was chosen for its low dropout voltage (1.1V) allowing operation from a 5V USB supply.

**Issue encountered**: Initial board revision had the bulk capacitor too far from the ESP32 VDD pin (12mm trace). This caused intermittent brownout resets during Wi-Fi association. Fixed by moving the capacitor placement adjacent to the ESP32 pin in revision 2.

## 6. Communication Protocol Assignment

| Bus | Device | Rationale |
|-----|--------|-----------|
| I2C (400kHz) | BME280 | Low data rate, simple 2-wire, daisy-chainable |
| SPI | MFRC522 (NFC, for testing) | Higher throughput for tag read operations |
| UART | Debug console, GPS module (future) | Standard debug interface, GPS NMEA output |

## 7. PCB Manufacturing and Assembly

**Decision**: Outsource PCB fabrication, perform SMD assembly in-house.

**Rationale**: PCB fabrication requires equipment (CNC mill or etching) not available to the team. SMD hand assembly, while slower, provides learning opportunities and eliminates the minimum order quantity and lead time of external PCBA services.

**Process**: Hot plate reflow for passive components (0603 resistors, capacitors), hand soldering iron for ICs and connectors. Multiple rework cycles were needed due to insufficient solder paste on QFN pads.
