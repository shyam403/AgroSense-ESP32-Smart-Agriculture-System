"use strict";
/* Control wiring: mode buttons, pump buttons, threshold slider.
   In demo mode commands drive the in-browser simulator; in live mode they
   are published as JSON to the configured command topic. Every user action
   is validated (threshold must be an integer 0..100) before sending. */
const Controls = (() => {
  let sendCommand = () => false;
  let log = () => {};
  function init(commandCb, logCb) {
    sendCommand = commandCb; log = logCb;
    const range = document.getElementById("thresholdRange");
    const val = document.getElementById("thresholdVal");
    const msg = document.getElementById("thresholdMsg");
    const saved = parseInt(localStorage.getItem("agrosense.threshold") || "", 10);
    if (Number.isFinite(saved) && saved >= 5 && saved <= 80) {
      range.value = String(saved); val.textContent = String(saved);
    }
    range.addEventListener("input", () => { val.textContent = range.value; });
    document.getElementById("thresholdApply").addEventListener("click", () => {
      const v = parseInt(range.value, 10);
      if (!Number.isInteger(v) || v < 0 || v > 100) {
        msg.textContent = "Invalid threshold — enter 5–80 %.";
        log("Threshold rejected: out of range", "error");
        return;
      }
      localStorage.setItem("agrosense.threshold", String(v));
      if (sendCommand({ cmd: "set_threshold", value: v })) {
        msg.textContent = `Threshold set to ${v} %`;
        log(`Threshold -> ${v} %`, "ok");
      } else {
        msg.textContent = "Not sent (see log).";
      }
    });
    const bind = (id, obj, label) => document
      .getElementById(id).addEventListener("click", () => {
        if (sendCommand(obj)) log(`${label} command sent`, "ok");
      });
    bind("modeAutoBtn", { cmd: "auto" }, "AUTO mode");
    bind("modeManualBtn", { cmd: "manual" }, "MANUAL mode");
    bind("pumpOnBtn", { cmd: "pump_on" }, "Pump ON");
    bind("pumpOffBtn", { cmd: "pump_off" }, "Pump OFF");
  }
  return { init };
})();
