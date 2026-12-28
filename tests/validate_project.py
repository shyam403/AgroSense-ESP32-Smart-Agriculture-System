#!/usr/bin/env python3
"""Whole-project validation: JSON parse, JS syntax (node --check), local
file-reference existence, required-structure and credential-hygiene checks.
Exit 0 = all executed checks passed. Run from anywhere:
    python tests/validate_project.py
"""
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FAILURES = []


def check(name, ok, detail=""):
    print(f"{'PASS' if ok else 'FAIL'}  {name}" + (f"  ({detail})" if detail else ""))
    if not ok:
        FAILURES.append(name)
    return ok


def main():
    # 1. JSON validity (diagram + any other .json we ship)
    for rel in ["simulation/diagram.json"]:
        p = ROOT / rel
        try:
            data = json.loads(p.read_text(encoding="utf-8"))
            check(f"JSON parses: {rel}", isinstance(data, dict))
        except Exception as e:  # noqa: BLE001
            check(f"JSON parses: {rel}", False, str(e))

    # 2. JavaScript syntax via node --check
    for rel in ["dashboard/js/app.js", "dashboard/js/mock-data.js",
                "dashboard/js/charts.js", "dashboard/js/mqtt-client.js",
                "dashboard/js/controls.js"]:
        r = subprocess.run(["node", "--check", str(ROOT / rel)],
                           capture_output=True, text=True)
        check(f"node --check {rel}", r.returncode == 0,
              (r.stderr or "").strip()[:160] if r.returncode else "")

    # 3. Required structure / files exist (no empty placeholder dirs)
    required = [
        "firmware/src/main.cpp", "firmware/platformio.ini", "firmware/partitions.csv",
        "simulation/diagram.json", "simulation/wokwi.toml",
        "dashboard/index.html", "dashboard/css/style.css",
        "hardware/bill-of-materials.csv",
        "hardware/enclosure/openscad/agrosense_enclosure.scad",
        "docs/PROJECT_REPORT.md", "docs/USER_MANUAL.md", "docs/TROUBLESHOOTING.md",
        "README.md", "LICENSE", ".gitignore", ".github/workflows/ci.yml",
        "tests/firmware/test_logic.py",
    ]
    missing = [r for r in required if not (ROOT / r).is_file()]
    check("required files present", not missing, ", ".join(missing))

    # 4. Local references in README/index.html resolve
    broken = []
    for src in [ROOT / "README.md", ROOT / "dashboard/index.html"]:
        text = src.read_text(encoding="utf-8", errors="ignore")
        for ref in re.findall(r'(?:href|src)="([^"#]+)"', text):
            if ref.startswith(("http", "//", "mailto:")):
                continue
            if not (src.parent / ref.split("#")[0]).exists():
                broken.append(f"{src.name} -> {ref}")
    check("local href/src references resolve", not broken, "; ".join(broken[:6]))

    # 5. No hardcoded real-looking credentials in firmware
    cfg = (ROOT / "firmware/include/config.h").read_text(encoding="utf-8")
    check("placeholder WiFi SSID only", '"YOUR_WIFI_SSID"' in cfg)
    check("placeholder OTA password only", '"change-me-ota-password"' in cfg)

    # 6. Wokwi firmware path points at the PlatformIO esp32dev output
    toml = (ROOT / "simulation/wokwi.toml").read_text(encoding="utf-8")
    check("wokwi.toml firmware path", 'firmware = "firmware.bin"' in toml)
    check("prebuilt simulation firmware.bin present",
          (ROOT / "simulation/firmware.bin").stat().st_size > 100000)

    # 7. Diagram wiring covers every firmware pin
    diagram = json.loads((ROOT / "simulation/diagram.json").read_text(encoding="utf-8"))
    pins = " ".join(c[0] + c[1] for c in diagram.get("connections", []))
    for gpio in ["GPIO34", "GPIO35", "GPIO4", "GPIO26", "GPIO25", "GPIO33", "GPIO21", "GPIO22"]:
        check(f"diagram wires {gpio}", gpio in pins)

    # 8. CI workflow references the real build commands
    ci = (ROOT / ".github/workflows/ci.yml").read_text(encoding="utf-8")
    check("CI runs pio build", "pio run" in ci)
    check("CI runs node --check", "node --check" in ci)

    print(f"\n{'ALL CHECKS PASSED' if not FAILURES else 'FAILURES: ' + ', '.join(FAILURES)}")
    return 1 if FAILURES else 0


if __name__ == "__main__":
    sys.exit(main())
