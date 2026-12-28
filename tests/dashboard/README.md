# Dashboard Tests

Syntax and structure validation for the web dashboard:

```bash
node --check dashboard/js/app.js
node --check dashboard/js/mock-data.js
node --check dashboard/js/charts.js
node --check dashboard/js/mqtt-client.js
node --check dashboard/js/controls.js
python tests/validate_project.py
```

Live-mode behaviour (broker connect, telemetry rendering, command publish)
requires a WebSocket MQTT broker and is exercised manually per
`dashboard/README.md`; CI runs the syntax + structure checks above.
