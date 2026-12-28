# Firmware Tests

Host-side tests for the firmware's pure logic (calibration mapping,
irrigation hysteresis/timeout/fault decisions, MQTT payload schema) live at
[`../../tests/firmware/test_logic.py`](../../tests/firmware/test_logic.py)
and run with plain Python — no PlatformIO `native` env needed:

```bash
python ../../tests/firmware/test_logic.py
```

On-device behaviour (tasks, WiFi, OLED, deep sleep) is validated by:

- `pio run` (compile + link, incl. header dependency checking)
- the Wokwi simulation in `../../simulation/` (interactive)
- serial-log inspection (`pio device monitor`)

See `../../FINAL_TEST_REPORT.md` for recorded results.
