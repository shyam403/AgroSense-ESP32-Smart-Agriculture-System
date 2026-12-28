#!/usr/bin/env python3
"""Host-side logic tests for AgroSense.

Why Python mirrors? The firmware logic under test (soil/light calibration
mapping and the irrigation decision table) is pure arithmetic with no
hardware dependency, so it can be verified on any host without recompiling
firmware for a `native` PlatformIO env. The functions below are line-for-line
mirrors of firmware/src/calibration.cpp and the decision rules in
firmware/src/irrigation.cpp (constants from firmware/include/config.h).
Run:  python tests/firmware/test_logic.py   -> exit 0 = all pass.
"""
import sys

SOIL_DRY, SOIL_WET = 3200, 1200
LDR_DARK, LDR_BRIGHT = 3500, 300
THRESHOLD, HYST, MAX_RUN_MS, COOLDOWN_MS = 35, 8, 60000, 30000


def clamp(v, lo=0, hi=100):
    return max(lo, min(hi, v))


def soil_pct(raw):
    return clamp(round(100.0 * (raw - SOIL_DRY) / (SOIL_WET - SOIL_DRY)))


def light_pct(raw):
    return clamp(round(100.0 * (raw - LDR_DARK) / (LDR_BRIGHT - LDR_DARK)))


def decide(soil, pump_on, mode, sensor_ok, run_ms, since_off_ms):
    """Mirror of Irrigation::update decision outcomes.
    Returns 'START' | 'STOP' | 'KEEP' | 'LOCKED'."""
    if not sensor_ok:
        return "STOP" if pump_on else "LOCKED"
    if pump_on and run_ms >= MAX_RUN_MS:
        return "STOP"
    if mode == "MANUAL":
        return "KEEP"
    if pump_on:
        return "STOP" if soil >= THRESHOLD + HYST else "KEEP"
    if since_off_ms < COOLDOWN_MS:
        return "KEEP"
    return "START" if soil < THRESHOLD else "KEEP"


def valid_telemetry(d):
    return (isinstance(d.get("soilMoisture"), (int, float))
            and isinstance(d.get("temperature"), (int, float))
            and d.get("pump") in ("ON", "OFF")
            and d.get("mode") in ("AUTO", "MANUAL"))


def valid_command(d):
    if not isinstance(d, dict):
        return False
    cmd = d.get("cmd")
    if cmd in ("pump_on", "pump_off", "auto", "manual", "telemetry", "sleep"):
        return True
    if cmd == "set_threshold":
        v = d.get("value")
        return isinstance(v, int) and not isinstance(v, bool) and 0 <= v <= 100
    return False


def main():
    fails = []

    def check(name, got, want):
        ok = got == want
        print(f"{'PASS' if ok else 'FAIL'}  {name}: got={got!r} want={want!r}")
        if not ok:
            fails.append(name)

    # Calibration mapping
    check("soil dry -> 0%", soil_pct(SOIL_DRY), 0)
    check("soil wet -> 100%", soil_pct(SOIL_WET), 100)
    check("soil mid -> 50%", soil_pct((SOIL_DRY + SOIL_WET) // 2), 50)
    check("soil overdry clamps 0%", soil_pct(4095), 0)
    check("soil supersaturated clamps 100%", soil_pct(0), 100)
    check("light dark -> 0%", light_pct(LDR_DARK), 0)
    check("light bright -> 100%", light_pct(LDR_BRIGHT), 100)
    check("light mid -> 50%", light_pct((LDR_DARK + LDR_BRIGHT) // 2), 50)

    # Irrigation decisions
    check("AUTO dry soil starts", decide(20, False, "AUTO", True, 0, 99999), "START")
    check("AUTO wet soil stays off", decide(60, False, "AUTO", True, 0, 99999), "KEEP")
    check("AUTO hysteresis stop at thr+8", decide(43, True, "AUTO", True, 1000, 0), "STOP")
    check("AUTO inside band keeps watering", decide(40, True, "AUTO", True, 1000, 0), "KEEP")
    check("cooldown blocks restart", decide(10, False, "AUTO", True, 0, 5000), "KEEP")
    check("60s timeout stops (AUTO)", decide(10, True, "AUTO", True, 60000, 0), "STOP")
    check("60s timeout stops (MANUAL)", decide(90, True, "MANUAL", True, 61000, 0), "STOP")
    check("MANUAL ignores soil", decide(5, False, "MANUAL", True, 0, 99999), "KEEP")
    check("sensor fault stops pump", decide(50, True, "AUTO", False, 1000, 0), "STOP")
    check("sensor fault locks start", decide(5, False, "AUTO", False, 0, 99999), "LOCKED")

    # MQTT payload schema (matches mqtt_service.cpp publish/parse rules)
    good = {"device": "agrosense-esp32", "temperature": 29.4, "humidity": 65.8,
            "soilMoisture": 42, "light": 72, "pump": "ON", "mode": "AUTO", "uptime": 120}
    check("valid telemetry accepted", valid_telemetry(good), True)
    check("telemetry missing soil rejected", valid_telemetry({"temperature": 1}), False)
    check("valid pump_on command", valid_command({"cmd": "pump_on"}), True)
    check("valid threshold command", valid_command({"cmd": "set_threshold", "value": 40}), True)
    check("threshold 101 rejected", valid_command({"cmd": "set_threshold", "value": 101}), False)
    check("threshold float rejected", valid_command({"cmd": "set_threshold", "value": 40.5}), False)
    check("unknown command rejected", valid_command({"cmd": "explode"}), False)

    print(f"\n{15 + 10 - len(fails)}/25 checks passed" if not fails else f"\nFAILED: {fails}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
