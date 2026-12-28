"use strict";
/* Demo-mode telemetry generator.
   EVERY value produced here is synthetic, created in the browser to preview
   the dashboard without hardware. The UI labels this source as DEMO in the
   header pill, the source line, and the connection panel. */
const MockData = (() => {
  const state = {
    temperature: 29.4, humidity: 65.8, soilMoisture: 42, light: 72,
    pump: false, mode: "AUTO", threshold: 35, firmware: "1.0.0 (demo)",
    device: "agrosense-esp32", uptimeBase: Date.now(), demo: true,
  };
  let t = 0;
  function next() {
    t += 1;
    // Gentle diurnal waves + noise so charts look alive but stay realistic.
    state.temperature = 29 + Math.sin(t / 18) * 2.2 + (Math.random() - 0.5) * 0.5;
    state.humidity = 66 + Math.cos(t / 22) * 6 + (Math.random() - 0.5) * 1.2;
    state.light = Math.max(4, Math.min(98, 62 + Math.sin(t / 25) * 30 + (Math.random() - 0.5) * 4));
    // Soil dries slowly; watering (AUTO below threshold) raises it.
    state.soilMoisture -= state.pump ? -2.4 : 0.14;
    state.soilMoisture += (Math.random() - 0.5) * 0.5;
    if (state.mode === "AUTO") {
      if (!state.pump && state.soilMoisture < state.threshold) state.pump = true;
      if (state.pump && state.soilMoisture >= state.threshold + 8) state.pump = false;
    }
    state.soilMoisture = Math.max(0, Math.min(99, state.soilMoisture));
    return sample();
  }
  function sample() {
    return {
      device: state.device,
      temperature: +state.temperature.toFixed(1),
      humidity: +state.humidity.toFixed(1),
      soilMoisture: Math.round(state.soilMoisture),
      light: Math.round(state.light),
      pump: state.pump ? "ON" : "OFF",
      mode: state.mode,
      threshold: state.threshold,
      uptime: Math.floor((Date.now() - state.uptimeBase) / 1000),
      firmware: state.firmware,
      demo: true,
    };
  }
  function applyCommand(cmd) {
    if (cmd.cmd === "pump_on") state.pump = true;
    if (cmd.cmd === "pump_off") state.pump = false;
    if (cmd.cmd === "auto") state.mode = "AUTO";
    if (cmd.cmd === "manual") state.mode = "MANUAL";
    if (cmd.cmd === "set_threshold" && Number.isFinite(cmd.value)) {
      state.threshold = Math.max(0, Math.min(100, cmd.value));
    }
    return sample();
  }
  return { next, sample, applyCommand };
})();
