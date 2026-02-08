# Crab's Ark

A localized flood prediction and warning system targeting semi-basement housing. Built around custom-designed PCBs with ESP32, environmental sensors, and a camera module for real-time water level monitoring and early evacuation alerts.

Developed by **Social Crab**, a sub-team of BitCrab Embedded Systems Club at Yonsei University, as part of the 2024 IHEI Workstation Social Innovation Project.

## Background

In 2023, flooding at the Gongmyeong 2 Underpass and recurring semi-basement housing floods across South Korea resulted in fatalities. Existing flood countermeasures focus primarily on preventing floods themselves (e.g., drainage infrastructure, levees) rather than protecting individuals when these systems fail. When flooding exceeds design capacity, human casualties remain inevitable under current approaches.

Crab's Ark shifts the focus from flood prevention to **flood prediction and civilian warning**, starting with semi-basement housing units that are disproportionately vulnerable to flash flooding.

## System Overview

```
+-------------------+     +-------------------+     +-------------------+
| Water Level       |     | Environmental     |     | ESP32-CAM         |
| Sensor            |     | Sensors (Temp,    |     | (Visual Water     |
| (Ultrasonic/      |     |  Humidity,        |     |  Level Detection) |
|  Pressure)        |     |  Pressure)        |     |                   |
+---------+---------+     +---------+---------+     +---------+---------+
          |                         |                         |
          +------------+------------+------------+------------+
                       |
              +--------v---------+
              | Custom PCB       |
              | (ESP32-based)    |
              | I2C / SPI / UART |
              +--------+---------+
                       |
              +--------v---------+
              | Data Processing  |
              | & Alert Logic    |
              +--------+---------+
                       |
              +--------v---------+
              | Warning System   |
              | (Buzzer / App /  |
              |  Push Notif.)    |
              +------------------+
```

## Hardware Design

### Custom PCB

The PCB was designed from scratch rather than using off-the-shelf development boards, driven by requirements for power efficiency, form factor constraints, and sensor integration density.

- **MCU**: ESP32 (dual-core, Wi-Fi/BLE capable)
- **Camera**: Custom ESP32-CAM module layout (redesigned from commercial module for size and integration requirements)
- **Power**: Custom power supply circuit with voltage regulation, tested extensively with bench power supply and multimeter verification
- **Communication**: I2C, SPI, and UART buses for multi-sensor data acquisition
- **Design Tool**: Altium Designer
- **Manufacturing**: PCB fabricated via external vendor, SMD components hand-soldered

### Design Process

1. **Component selection and testing**: Evaluated sensors and camera modules against criteria including power consumption, accuracy, cost, and environmental tolerance. Replaced Raspberry Pi Camera with ESP32-CAM module based on power and cost analysis.
2. **Breadboard prototyping**: Verified circuit functionality and measured actual component values before committing to PCB layout.
3. **Schematic and layout**: Designed schematic and PCB layout in Altium Designer, incorporating lessons from the Raspberry Pi Pico Hardware Design Guide.
4. **Fabrication and assembly**: Ordered PCBs from manufacturer, performed SMD hand-soldering using hot plate reflow and soldering iron.
5. **Bring-up and debug**: Systematic board bring-up with power rail verification, continuity testing, and peripheral communication validation.

### Challenges Encountered

- SMD hand-soldering on fine-pitch components required multiple rework cycles using hot plate reflow.
- Component value mismatches between datasheet specifications and actual measured values required iterative debugging.
- ESP32-CAM module integration required custom PCB layout rather than using the commercial breakout board due to form factor constraints.

## Communication Protocols

| Protocol | Usage |
|----------|-------|
| I2C | Environmental sensors (temperature, humidity, pressure) |
| SPI | High-speed data transfer for camera module interface |
| UART | Debug output, inter-module communication |

## Project Timeline

| Phase | Period | Status |
|-------|--------|--------|
| Requirements analysis and component research | 2023-2 | Complete |
| Communication protocol study (I2C, SPI, UART) | 2024 Mar | Complete |
| Hardware design guide study (RPi Pico reference) | 2024 Mar-Apr | Complete |
| Component procurement and power supply testing | 2024 Apr | Complete |
| Breadboard prototyping and circuit validation | 2024 Apr-May | Complete |
| ESP32-CAM module testing | 2024 May | Complete |
| PCB schematic and layout design (Altium) | 2024 May | Complete |
| PCB fabrication and SMD assembly | 2024 May | Complete |
| Board bring-up and debugging | 2024 May-Jun | In Progress |
| Software development on test hardware | Planned | Pending |
| AI model research for flood prediction | Planned | Pending |

## Repository Structure

```
crabs-ark/
├── hardware/
│   ├── schematic/          # Altium schematic files
│   ├── pcb-layout/         # Altium PCB layout files
│   ├── bom/                # Bill of materials
│   └── datasheets/         # Component datasheets
├── firmware/
│   ├── src/                # ESP32 firmware source
│   ├── drivers/            # Sensor and camera drivers
│   └── platformio.ini
├── software/
│   ├── data-processing/    # Sensor data aggregation and analysis
│   └── alert-system/       # Warning notification logic
├── docs/
│   ├── design-decisions.md # Hardware design rationale
│   ├── debug-log.md        # Board bring-up and debug notes
│   └── protocols.md        # Communication protocol reference
├── tests/
│   ├── sensor-validation/  # Sensor accuracy test scripts
│   └── power-tests/        # Power consumption measurements
└── README.md
```

## Key Learnings

- End-to-end custom PCB development workflow: from schematic capture through fabrication, assembly, and bring-up.
- Practical differences between breadboard prototypes and production PCB behavior (parasitic capacitance, ground plane effects, trace impedance).
- SMD rework techniques and systematic debugging methodology for embedded hardware.
- Importance of measuring actual component values rather than relying solely on datasheet nominal specifications.

## Team

Social Crab is a sub-team of BitCrab, an embedded systems club founded at Yonsei University in 2022. The team focuses on applying IoT technology to social impact problems.

## License

This project was developed under Yonsei University's Institute for Higher Education Innovation (IHEI) Workstation program.
