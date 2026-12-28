"use strict";
/* Chart.js wrappers: main multi-line chart + pump state step chart. */
const Charts = (() => {
  let main = null, pump = null;
  const MAX = 60;
  const labels = [];
  const series = { soil: [], temp: [], hum: [], light: [], pump: [] };
  let dark = false;

  function colors() {
    return dark
      ? { soil: "#6fc25e", temp: "#ff9f68", hum: "#6ec6ff", light: "#ffd166", grid: "#33471f", tick: "#a9bd96" }
      : { soil: "#3e8e2f", temp: "#e07a3f", hum: "#2f7fb8", light: "#d9a400", grid: "#e2ecd2", tick: "#5b6b4e" };
  }
  function axisOpts(c) {
    return { ticks: { color: c.tick }, grid: { color: c.grid },
             border: { color: c.grid } };
  }
  function init() {
    if (typeof Chart === "undefined") {
      console.warn("Chart.js not loaded (offline?) - charts disabled, cards still update.");
      return;
    }
    const c = colors();
    const ctx = document.getElementById("mainChart");
    main = new Chart(ctx, {
      type: "line",
      data: { labels, datasets: [
        { label: "Soil %", data: series.soil, borderColor: c.soil, tension: .35, pointRadius: 0, borderWidth: 2 },
        { label: "Temp °C", data: series.temp, borderColor: c.temp, tension: .35, pointRadius: 0, borderWidth: 2 },
        { label: "Humidity %", data: series.hum, borderColor: c.hum, tension: .35, pointRadius: 0, borderWidth: 2 },
        { label: "Light %", data: series.light, borderColor: c.light, tension: .35, pointRadius: 0, borderWidth: 2 },
      ]},
      options: { responsive: true, maintainAspectRatio: false,
        animation: false,
        interaction: { mode: "index", intersect: false },
        scales: { x: axisOpts(c), y: { ...axisOpts(c), suggestedMin: 0, suggestedMax: 100 } } },
    });
    pump = new Chart(document.getElementById("pumpChart"), {
      type: "line",
      data: { labels, datasets: [
        { label: "Pump (1=ON)", data: series.pump, borderColor: c.soil,
          stepped: true, pointRadius: 0, fill: true,
          backgroundColor: dark ? "rgba(111,194,94,.25)" : "rgba(62,142,47,.18)" },
      ]},
      options: { responsive: true, maintainAspectRatio: false, animation: false,
        plugins: { legend: { display: false } },
        scales: { x: axisOpts(c), y: { ...axisOpts(c), min: 0, max: 1, ticks: { stepSize: 1 } } } },
    });
  }
  function push(sample) {
    const t = new Date(sample.receivedAt || Date.now());
    labels.push(t.toTimeString().slice(0, 8));
    series.soil.push(sample.soilMoisture);
    series.temp.push(sample.temperature);
    series.hum.push(sample.humidity);
    series.light.push(sample.light);
    series.pump.push(sample.pump === "ON" ? 1 : 0);
    if (labels.length > MAX) {
      labels.shift();
      ["soil", "temp", "hum", "light", "pump"].forEach((k) => series[k].shift());
    }
    if (main) main.update("none");
    if (pump) pump.update("none");
  }
  function setTheme(isDark) {
    dark = isDark;
    if (main) { main.destroy(); pump.destroy(); init(); }
  }
  return { init, push, setTheme };
})();
