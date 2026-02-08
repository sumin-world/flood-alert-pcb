"""Sensor validation test suite.

Simulates sensor readings and verifies the AlertManager produces
correct alert levels for various flood scenarios.

Usage:
    python -m pytest test_alert_logic.py -v
"""

import sys
import os

# Minimal Python-side reimplementation of AlertManager logic for testing.
# The actual firmware runs on ESP32; this validates the threshold logic independently.


class AlertLevel:
    NONE = 0
    WATCH = 1
    WARNING = 2
    CRITICAL = 3

    NAMES = {0: "NONE", 1: "WATCH", 2: "WARNING", 3: "CRITICAL"}


class Thresholds:
    def __init__(
        self,
        water_watch_cm=5.0,
        water_warning_cm=15.0,
        water_critical_cm=30.0,
        water_rise_rate_cm_min=2.0,
        pressure_drop_watch_hpa=-3.0,
        pressure_drop_warn_hpa=-6.0,
    ):
        self.water_watch_cm = water_watch_cm
        self.water_warning_cm = water_warning_cm
        self.water_critical_cm = water_critical_cm
        self.water_rise_rate_cm_min = water_rise_rate_cm_min
        self.pressure_drop_watch_hpa = pressure_drop_watch_hpa
        self.pressure_drop_warn_hpa = pressure_drop_warn_hpa


def evaluate_alert(
    water_level_cm: float,
    rise_rate_cm_min: float,
    pressure_delta_hpa: float,
    current_level: int,
    thresholds: Thresholds,
) -> int:
    """Pure-function version of AlertManager::evaluate for testing."""
    level = AlertLevel.NONE

    # Water level absolute thresholds
    if water_level_cm >= thresholds.water_critical_cm:
        level = AlertLevel.CRITICAL
    elif water_level_cm >= thresholds.water_warning_cm:
        level = AlertLevel.WARNING
    elif water_level_cm >= thresholds.water_watch_cm:
        level = AlertLevel.WATCH

    # Rate of rise escalation
    if rise_rate_cm_min >= thresholds.water_rise_rate_cm_min:
        if level < AlertLevel.WARNING:
            level = AlertLevel.WARNING

    # Barometric pressure supplementary
    if pressure_delta_hpa <= thresholds.pressure_drop_warn_hpa:
        if level < AlertLevel.WARNING:
            level = AlertLevel.WARNING
    elif pressure_delta_hpa <= thresholds.pressure_drop_watch_hpa:
        if level < AlertLevel.WATCH:
            level = AlertLevel.WATCH

    return level


# --- Tests ---


def test_no_alert_dry_conditions():
    t = Thresholds()
    level = evaluate_alert(0.0, 0.0, 0.0, AlertLevel.NONE, t)
    assert level == AlertLevel.NONE


def test_watch_on_water_threshold():
    t = Thresholds()
    level = evaluate_alert(5.0, 0.0, 0.0, AlertLevel.NONE, t)
    assert level == AlertLevel.WATCH


def test_warning_on_water_threshold():
    t = Thresholds()
    level = evaluate_alert(15.0, 0.0, 0.0, AlertLevel.NONE, t)
    assert level == AlertLevel.WARNING


def test_critical_on_water_threshold():
    t = Thresholds()
    level = evaluate_alert(30.0, 0.0, 0.0, AlertLevel.NONE, t)
    assert level == AlertLevel.CRITICAL


def test_rate_of_rise_escalates_to_warning():
    t = Thresholds()
    # Water at WATCH level but rising fast -> should escalate to WARNING
    level = evaluate_alert(6.0, 2.5, 0.0, AlertLevel.NONE, t)
    assert level == AlertLevel.WARNING


def test_pressure_drop_triggers_watch():
    t = Thresholds()
    # No water but pressure dropping -> WATCH
    level = evaluate_alert(0.0, 0.0, -4.0, AlertLevel.NONE, t)
    assert level == AlertLevel.WATCH


def test_pressure_drop_severe_triggers_warning():
    t = Thresholds()
    # No water but severe pressure drop -> WARNING
    level = evaluate_alert(0.0, 0.0, -7.0, AlertLevel.NONE, t)
    assert level == AlertLevel.WARNING


def test_combined_water_and_pressure():
    t = Thresholds()
    # Water at WATCH + pressure drop -> WARNING
    level = evaluate_alert(8.0, 0.0, -7.0, AlertLevel.NONE, t)
    assert level == AlertLevel.WARNING


def test_critical_overrides_all():
    t = Thresholds()
    level = evaluate_alert(35.0, 5.0, -10.0, AlertLevel.NONE, t)
    assert level == AlertLevel.CRITICAL


def test_below_all_thresholds():
    t = Thresholds()
    level = evaluate_alert(2.0, 0.5, -1.0, AlertLevel.NONE, t)
    assert level == AlertLevel.NONE


if __name__ == "__main__":
    tests = [
        test_no_alert_dry_conditions,
        test_watch_on_water_threshold,
        test_warning_on_water_threshold,
        test_critical_on_water_threshold,
        test_rate_of_rise_escalates_to_warning,
        test_pressure_drop_triggers_watch,
        test_pressure_drop_severe_triggers_warning,
        test_combined_water_and_pressure,
        test_critical_overrides_all,
        test_below_all_thresholds,
    ]

    passed = 0
    failed = 0
    for test in tests:
        try:
            test()
            print(f"  PASS: {test.__name__}")
            passed += 1
        except AssertionError as e:
            print(f"  FAIL: {test.__name__} - {e}")
            failed += 1

    print(f"\n{passed} passed, {failed} failed")
    sys.exit(1 if failed > 0 else 0)
