"use strict";
/* AgroSense dashboard application.
   Two clearly separated data sources:
   - DEMO: MockData simulator (default). UI is labelled DEMO everywhere.
   - LIVE: MQTT.js over WebSocket to a user-configured broker.
   Preferences (theme, threshold, broker/topics) persist in localStorage. */
(() => {
  const $ = (id) => document.getElementById(id);
  let mode = "demo";
  let demoTimer = null;
  let lastSample = null;
  const history = [];

  // ---- Theme ---------------------------------------------------------------
  const savedTheme = localStorage.getItem("agrosense.theme") || "light";
  document.documentElement.dataset.theme = savedTheme;
  $("themeToggle").addEventListener("click", () => {
    const next = document.documentElement.dataset.theme === "dark" ? "light" : "dark";
    document.documentElement.dataset.theme = next;
    localStorage.setItem("agrosense.theme", next);
    Charts.setTheme(next === "dark");
  });

  // Restore saved connection fields
  for (const [key, id] of [["agrosense.broker", "brokerUrl"],
                           ["agrosense.telemetryTopic", "telemetryTopic"],
                           ["agrosense.commandTopic", "commandTopic"]]) {
    const v = localStorage.getItem(key);
    if (v) $(id).value = v;
  }

  // ---- Event log ------------------------------------------------------------
  function log(text, kind = "ok") {
    const li = document.createElement("li");
    if (kind !== "ok") li.className = kind;
    li.textContent = `${new Date().toTimeString().slice(0, 8)}  ${text}`;
    const list = $("eventLog");
    list.prepend(li);
    while (list.children.length > 80) list.lastChild.remove();
    console.log("[AgroSense]", text);
  }
  $("clearLogBtn").addEventListener("click", () => { $("eventLog").innerHTML = ""; });

  // ---- Rendering -------------------------------------------------------------
  function fmtUptime(sec) {
    if (!Number.isFinite(sec)) return "–";
    const m = Math.floor(sec / 60), s = sec % 60;
    return m > 0 ? `${m}m ${s}s` : `${s}s`;
  }
  function render(d) {
    lastSample = d;
    $("soilVal").textContent = d.soilMoisture;
    $("soilMeter").style.width = `${d.soilMoisture}%`;
    $("soilHint").textContent = d.soilMoisture < (d.threshold ?? 35)
      ? "Dry — irrigation due (AUTO)" : "Moisture OK";
    $("tempVal").textContent = Number(d.temperature).toFixed(1);
    $("humVal").textContent = Number(d.humidity).toFixed(1);
    $("lightVal").textContent = d.light;
    $("lightMeter").style.width = `${d.light}%`;
    $("pumpVal").textContent = d.pump;
    $("pumpHint").textContent = d.pump === "ON" ? "Watering now" : "Relay released";
    $("modeVal").textContent = d.mode;
    $("wifiVal").textContent = d.demo ? "— (demo)" : "connected";
    $("mqttVal").textContent = d.demo ? "— (demo)" : "connected";
    $("uptimeVal").textContent = fmtUptime(d.uptime);
    $("fwVal").textContent = d.firmware || "–";
    $("deviceVal").textContent = d.device || "agrosense-esp32";
    if (Number.isFinite(d.threshold)) {
      $("thresholdRange").value = String(d.threshold);
      $("thresholdVal").textContent = String(d.threshold);
    }
    Charts.push(d);
    history.unshift(d);
    if (history.length > 12) history.pop();
    $("historyBody").innerHTML = history.map((h) => {
      const t = new Date(h.receivedAt || Date.now()).toTimeString().slice(0, 8);
      return `<tr><td>${t}</td><td>${h.soilMoisture}</td><td>${h.temperature}</td>` +
        `<td>${h.humidity}</td><td>${h.light}</td><td>${h.pump}</td></tr>`;
    }).join("");
  }

  // ---- Command dispatch --------------------------------------------------------
  function sendCommand(obj) {
    if (mode === "demo") {
      const s = MockData.applyCommand(obj);
      s.receivedAt = Date.now();
      render(s);
      return true;
    }
    const topic = $("commandTopic").value.trim();
    if (!topic) { log("Command topic is empty — not sending", "error"); return false; }
    return LiveMqtt.publish(topic, obj);
  }

  // ---- Mode switching ------------------------------------------------------------
  function setSourcePill() {
    const pill = $("connPill");
    if (mode === "demo") {
      pill.textContent = "DEMO — simulated data";
      pill.className = "pill pill-demo";
      $("sourceLabel").textContent = "Source: built-in simulator (not a real device)";
      $("mqttState").textContent = "Demo mode — no broker connection.";
    } else {
      pill.textContent = "LIVE MQTT";
      pill.className = "pill pill-live";
      $("sourceLabel").textContent = "Source: MQTT broker (live device data)";
      $("mqttState").textContent = "Not connected — press Connect.";
    }
    $("connectBtn").disabled = mode !== "live";
    $("disconnectBtn").disabled = true;
  }
  function startDemo() {
    stopDemo();
    demoTimer = setInterval(() => {
      const s = MockData.next();
      s.receivedAt = Date.now();
      render(s);
    }, 2000);
  }
  function stopDemo() { if (demoTimer) { clearInterval(demoTimer); demoTimer = null; } }

  $("sourceMode").addEventListener("change", (e) => {
    mode = e.target.value;
    localStorage.setItem("agrosense.sourceMode", mode);
    if (mode === "demo") {
      LiveMqtt.disconnect();
      log("Switched to DEMO mode (simulated data)", "warn");
      startDemo();
    } else {
      stopDemo();
      log("Switched to LIVE MQTT mode — configure broker and press Connect", "warn");
    }
    setSourcePill();
  });

  $("connectBtn").addEventListener("click", () => {
    const url = $("brokerUrl").value.trim();
    const topic = $("telemetryTopic").value.trim();
    if (!/^wss?:\/\//.test(url)) { log("Broker URL must start with ws:// or wss://", "error"); return; }
    if (!topic) { log("Telemetry topic is empty", "error"); return; }
    localStorage.setItem("agrosense.broker", url);
    localStorage.setItem("agrosense.telemetryTopic", topic);
    localStorage.setItem("agrosense.commandTopic", $("commandTopic").value.trim());
    const ok = LiveMqtt.connect(url, topic, render, (text, kind) => {
      log(text, kind);
      $("mqttState").textContent = text;
      $("disconnectBtn").disabled = !LiveMqtt.isConnected();
    });
    if (ok) { $("disconnectBtn").disabled = false; $("connectBtn").disabled = true; }
  });
  $("disconnectBtn").addEventListener("click", () => {
    LiveMqtt.disconnect();
    $("connectBtn").disabled = mode !== "live";
    $("disconnectBtn").disabled = true;
    $("mqttState").textContent = "Disconnected.";
    log("Disconnected from broker", "warn");
  });

  // ---- Boot ---------------------------------------------------------------------
  const savedMode = localStorage.getItem("agrosense.sourceMode");
  if (savedMode === "live") { mode = "live"; $("sourceMode").value = "live"; }
  Charts.init();
  if (document.documentElement.dataset.theme === "dark") Charts.setTheme(true);
  Controls.init(sendCommand, log);
  setSourcePill();
  if (mode === "demo") startDemo();
  log(mode === "demo"
    ? "Dashboard ready in DEMO mode — values are simulated in your browser."
    : "Dashboard ready in LIVE mode — press Connect to receive device telemetry.", "warn");
})();
