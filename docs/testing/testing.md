# Testing Guide

Automated checks shipped with the repo:

```bash
# Host-side logic tests (calibration mapping, irrigation hysteresis/timeout
# decisions, MQTT payload schema) - pure Python mirrors of firmware logic
python tests/firmware/test_logic.py

# Whole-project validation: JSON parse, JS syntax (node --check),
# local link existence, README/structure checks
python tests/validate_project.py

# Firmware compile + size
cd firmware && pio run && pio run -t size
```

Manual/interactive checks (cannot be automated headlessly):

- Wokwi: drag soil potentiometer across threshold/hysteresis, hold the
  button for deep sleep, click DHT22 to change values, watch OLED pages.
- Dashboard: demo mode charts/cards/controls; live mode against a public
  broker with a real ESP32 publishing telemetry.
- Hardware bench: two-point soil calibration, relay polarity check with an
  LED before connecting any pump, deep-sleep current measurement.

Results from the actual build environment are recorded in
`FINAL_TEST_REPORT.md` (never upgraded to PASS without execution).
