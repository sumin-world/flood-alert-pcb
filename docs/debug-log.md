# Board Bring-up and Debug Log

Chronological record of issues encountered during PCB bring-up and their resolutions.

## Board Revision 1 (2024-05-22)

### Issue 1: ESP32 fails to boot (no serial output)

**Symptom**: After powering board via USB, no output on serial monitor at 115200 baud. LED does not blink. Current draw is ~15mA (expected: ~80mA idle).

**Diagnosis**:
1. Verified 3.3V rail with multimeter: 3.28V (within spec).
2. Checked EN pin: floating at 1.8V instead of 3.3V.
3. Root cause: Pull-up resistor on EN pin (10k to 3.3V) had a cold solder joint. Resistance measured at 47k due to partial contact.

**Fix**: Reflowed the EN pull-up resistor with fresh solder and flux. Confirmed 3.3V on EN pin. ESP32 booted successfully.

**Prevention**: Added pull-up resistor value verification to bring-up checklist.

### Issue 2: Brownout reset during Wi-Fi connection

**Symptom**: ESP32 boots and runs sensor initialization, but resets with "Brownout detector was triggered" when attempting WiFi.begin().

**Diagnosis**:
1. Measured 3.3V rail with oscilloscope during Wi-Fi TX burst.
2. Observed voltage dip to 2.7V lasting ~2ms (brownout threshold is 2.8V).
3. Root cause: Bulk decoupling capacitor (100uF) placed 12mm from ESP32 VDD pin. Trace inductance prevents capacitor from sourcing current fast enough during TX bursts.

**Fix (temporary)**: Soldered a 100uF electrolytic capacitor directly across ESP32 VDD and GND pins with short wire leads.

**Fix (permanent, Rev 2)**: Moved bulk capacitor placement to within 3mm of ESP32 VDD pin in PCB layout.

### Issue 3: BME280 not detected on I2C bus

**Symptom**: I2C scan returns no devices found. BME280 should appear at 0x76 or 0x77.

**Diagnosis**:
1. Verified SDA/SCL connections with continuity test: OK.
2. Verified BME280 VDD: 3.3V OK.
3. Checked SDO pin (address select): floating.
4. Root cause: SDO pin was not connected in schematic. When floating, the address is indeterminate. The BME280 datasheet requires SDO to be connected to GND (0x76) or VDD (0x77).

**Fix**: Soldered a jumper wire from SDO to GND. BME280 detected at 0x76.

**Prevention**: Updated schematic to include SDO connection to GND via 0-ohm resistor (allows address change by replacing with wire to VDD).

## Board Revision 2 (2024-07-25)

### Changes from Rev 1:
- Bulk capacitor moved adjacent to ESP32 VDD pin.
- BME280 SDO pin connected to GND via 0R resistor.
- Added test points on all power rails and I2C bus.
- Increased ground plane copper pour.

### Issue 4: Ultrasonic sensor inconsistent readings

**Symptom**: HC-SR04 returns distance values with +-5cm variance at a fixed distance of 50cm.

**Diagnosis**:
1. Tested with bench power supply at exactly 5.00V: variance reduced to +-2cm.
2. Tested with USB power: variance at +-5cm.
3. Root cause: USB power supply noise coupling into the trigger/echo lines.

**Fix**: Added 100nF decoupling capacitor on HC-SR04 VCC pin and implemented 5-sample median filter in firmware. Combined hardware and software filtering reduced variance to +-0.5cm.

### Issue 5: ESP32-CAM module dark image

**Symptom**: Camera initializes successfully (OV2640 detected) but captured frames are completely black.

**Diagnosis**:
1. Verified XCLK output with oscilloscope: 20MHz clock present.
2. Verified PWDN pin: HIGH (should be LOW for active operation).
3. Root cause: PWDN pin active-low logic was inverted in the custom layout. The pull-up resistor should have been a pull-down.

**Fix**: Cut the trace to VDD on PWDN, soldered jumper to GND. Camera now captures frames correctly.

**Prevention**: Added camera module functional test to bring-up sequence before full firmware flash.
