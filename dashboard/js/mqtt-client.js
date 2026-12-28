"use strict";
/* Live MQTT over WebSocket (MQTT.js via CDN).
   Payloads are validated before they touch the UI; malformed messages are
   logged and dropped. Commands use the exact JSON schema the firmware
   expects: {"cmd":"pump_on"} / {"cmd":"set_threshold","value":40} ... */
const LiveMqtt = (() => {
  let client = null;
  let onSample = () => {};
  let onLog = () => {};

  function validSample(d) {
    const num = (v) => typeof v === "number" && Number.isFinite(v);
    return d && num(d.soilMoisture) && num(d.temperature) && num(d.humidity)
      && num(d.light) && (d.pump === "ON" || d.pump === "OFF")
      && (d.mode === "AUTO" || d.mode === "MANUAL");
  }
  function connect(url, topic, sampleCb, logCb) {
    onSample = sampleCb; onLog = logCb;
    if (typeof mqtt === "undefined") {
      // MQTT.js loads from CDN; offline use falls back to demo mode gracefully.
      onLog("MQTT.js library unavailable (check network/CDN) — staying in demo mode.", "error");
      return false;
    }
    disconnect();
    client = mqtt.connect(url, { clean: true, connectTimeout: 8000, reconnectPeriod: 4000 });
    client.on("connect", () => {
      onLog(`Connected to ${url}, subscribing to ${topic}`, "ok");
      client.subscribe(topic, (err) => {
        if (err) onLog(`Subscribe failed: ${err.message}`, "error");
      });
    });
    client.on("message", (t, payload) => {
      let d;
      try { d = JSON.parse(payload.toString()); }
      catch (e) { onLog(`Invalid JSON on ${t} — ignored`, "warn"); return; }
      if (!validSample(d)) { onLog(`Telemetry failed validation on ${t} — ignored`, "warn"); return; }
      d.receivedAt = Date.now(); d.demo = false;
      onSample(d);
    });
    client.on("error", (e) => onLog(`MQTT error: ${e.message}`, "error"));
    client.on("close", () => onLog("MQTT connection closed", "warn"));
    return true;
  }
  function publish(topic, obj) {
    if (!client || !client.connected) {
      onLog("Cannot publish: not connected to broker (command not sent)", "error");
      return false;
    }
    const msg = JSON.stringify(obj);
    client.publish(topic, msg, { qos: 1 }, (err) => {
      if (err) onLog(`Publish failed: ${err.message}`, "error");
      else onLog(`> ${topic} ${msg}`, "ok");
    });
    return true;
  }
  function disconnect() {
    if (client) { try { client.end(true); } catch (e) { /* already closed */ } client = null; }
  }
  function isConnected() { return !!(client && client.connected); }
  return { connect, publish, disconnect, isConnected };
})();
