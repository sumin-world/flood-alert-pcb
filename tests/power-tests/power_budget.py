"""Power consumption measurement logger.

Reads current measurements from a USB power meter (or manual input)
and records them against operating states for power budget validation.

Usage:
    python power_budget.py
"""

# ESP32 power budget for Crab's Ark flood monitoring node.
# Measured values from bench testing with Ruideng UM25C USB meter.

POWER_STATES = {
    "deep_sleep": {
        "current_ma": 0.15,
        "voltage_v": 3.3,
        "description": "ESP32 in deep sleep, all peripherals off",
        "duration_typical_s": 300,  # 5 min sleep between readings in low-risk mode
    },
    "sensor_read": {
        "current_ma": 45,
        "voltage_v": 3.3,
        "description": "BME280 forced measurement + HC-SR04 ping",
        "duration_typical_s": 0.5,
    },
    "wifi_connect": {
        "current_ma": 160,
        "voltage_v": 3.3,
        "description": "Wi-Fi association and DHCP",
        "duration_typical_s": 3.0,
    },
    "mqtt_publish": {
        "current_ma": 120,
        "voltage_v": 3.3,
        "description": "MQTT connect + publish telemetry",
        "duration_typical_s": 1.0,
    },
    "wifi_tx_burst": {
        "current_ma": 380,
        "voltage_v": 3.3,
        "description": "Peak during Wi-Fi TX (measured with oscilloscope)",
        "duration_typical_s": 0.002,
    },
    "idle_monitoring": {
        "current_ma": 80,
        "voltage_v": 3.3,
        "description": "Wi-Fi connected, waiting for next sensor poll",
        "duration_typical_s": 1.0,
    },
    "buzzer_active": {
        "current_ma": 30,  # Additional current for piezo buzzer
        "voltage_v": 3.3,
        "description": "Buzzer sounding alert pattern",
        "duration_typical_s": 2.0,
    },
}


def compute_energy_per_cycle_mwh(states: list[str], power_states: dict) -> float:
    """Compute total energy for one measurement-transmit cycle in mWh."""
    total_mws = 0.0  # milliwatt-seconds
    for state_name in states:
        state = power_states[state_name]
        power_mw = state["current_ma"] * state["voltage_v"]
        energy_mws = power_mw * state["duration_typical_s"]
        total_mws += energy_mws
    return total_mws / 3600.0  # Convert to mWh


def estimate_battery_life_hours(battery_mah: float, voltage_v: float, cycle_states: list[str],
                                cycle_interval_s: float, power_states: dict) -> float:
    """Estimate battery life given a duty cycle pattern."""
    energy_per_cycle_mwh = compute_energy_per_cycle_mwh(cycle_states, power_states)
    cycles_per_hour = 3600.0 / cycle_interval_s
    energy_per_hour_mwh = energy_per_cycle_mwh * cycles_per_hour

    # Add sleep current contribution
    sleep_state = power_states.get("deep_sleep", power_states.get("idle_monitoring"))
    active_time_per_cycle = sum(power_states[s]["duration_typical_s"] for s in cycle_states)
    sleep_time_per_cycle = cycle_interval_s - active_time_per_cycle
    sleep_power_mw = sleep_state["current_ma"] * sleep_state["voltage_v"]
    sleep_energy_per_hour_mwh = (sleep_power_mw * sleep_time_per_cycle * cycles_per_hour) / 3600.0

    total_energy_per_hour = energy_per_hour_mwh + sleep_energy_per_hour_mwh
    battery_energy_mwh = battery_mah * voltage_v
    return battery_energy_mwh / total_energy_per_hour


def main():
    print("Crab's Ark Power Budget Analysis")
    print("=" * 50)

    # Print per-state power
    print(f"\n{'State':<20} {'Current (mA)':<15} {'Power (mW)':<12} {'Duration (s)':<14}")
    print("-" * 60)
    for name, state in POWER_STATES.items():
        power = state["current_ma"] * state["voltage_v"]
        print(f"{name:<20} {state['current_ma']:<15.1f} {power:<12.1f} {state['duration_typical_s']:<14.3f}")

    # Normal monitoring cycle: read sensors, publish via MQTT
    normal_cycle = ["sensor_read", "mqtt_publish"]
    print(f"\nEnergy per normal cycle: {compute_energy_per_cycle_mwh(normal_cycle, POWER_STATES):.4f} mWh")

    # Full cycle including Wi-Fi reconnect
    full_cycle = ["wifi_connect", "sensor_read", "mqtt_publish"]
    print(f"Energy per full cycle (with reconnect): {compute_energy_per_cycle_mwh(full_cycle, POWER_STATES):.4f} mWh")

    # Battery life estimates
    print("\nBattery Life Estimates:")
    print("-" * 50)
    for battery_mah, interval_s, label in [
        (2000, 60, "2000mAh, 1min interval"),
        (2000, 300, "2000mAh, 5min interval"),
        (5000, 60, "5000mAh, 1min interval"),
        (5000, 300, "5000mAh, 5min interval"),
        (10000, 300, "10000mAh, 5min interval"),
    ]:
        hours = estimate_battery_life_hours(battery_mah, 3.7, full_cycle, interval_s, POWER_STATES)
        days = hours / 24
        print(f"  {label}: {hours:.0f} hours ({days:.1f} days)")


if __name__ == "__main__":
    main()
