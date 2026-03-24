#include <Stepper.h>
#include <WiFi.h>
#include <WebServer.h>

// ---------------------------------------------------------------------------
// WiFi credentials — update these before uploading
// ---------------------------------------------------------------------------
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ---------------------------------------------------------------------------
// Stepper setup
// The 28BYJ-48 motor with a ULN2003 driver typically has 2048 steps/rev.
// ---------------------------------------------------------------------------
const int stepsPerRevolution = 2048;
Stepper myStepper(stepsPerRevolution, 2, 4, 3, 5);

// ---------------------------------------------------------------------------
// Web server on port 80
// ---------------------------------------------------------------------------
WebServer server(80);

// ---------------------------------------------------------------------------
// Motor state
// ---------------------------------------------------------------------------
volatile bool motorRunning = false;

// ---------------------------------------------------------------------------
// HTML page served to the browser
// ---------------------------------------------------------------------------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Stepper Motor Control</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: Arial, sans-serif;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      min-height: 100vh;
      background: #1a1a2e;
      color: #eee;
    }
    h1 { margin-bottom: 2rem; font-size: 1.8rem; letter-spacing: 2px; }
    #status {
      font-size: 1.2rem;
      margin-bottom: 1.5rem;
      padding: 0.4rem 1.2rem;
      border-radius: 999px;
      font-weight: bold;
    }
    .on  { background: #16c784; color: #000; }
    .off { background: #ea3943; color: #fff; }
    button {
      padding: 1rem 3rem;
      font-size: 1.2rem;
      border: none;
      border-radius: 12px;
      cursor: pointer;
      background: #e94560;
      color: white;
      transition: background 0.2s, transform 0.1s;
      letter-spacing: 1px;
    }
    button:hover  { background: #c73652; }
    button:active { transform: scale(0.97); }
  </style>
</head>
<body>
  <h1>Stepper Motor Control</h1>
  <div id="status" class="off">OFF</div>
  <button onclick="toggle()">Toggle Motor</button>

  <script>
    // Poll the current state every second so the UI stays in sync
    // if multiple devices are connected.
    function refresh() {
      fetch('/state')
        .then(r => r.json())
        .then(data => {
          const el = document.getElementById('status');
          if (data.running) {
            el.textContent = 'ON';
            el.className = 'on';
          } else {
            el.textContent = 'OFF';
            el.className = 'off';
          }
        });
    }

    function toggle() {
      fetch('/toggle', { method: 'POST' })
        .then(() => refresh());
    }

    setInterval(refresh, 1000);
    refresh();
  </script>
</body>
</html>
)rawliteral";

// ---------------------------------------------------------------------------
// Route handlers
// ---------------------------------------------------------------------------

// Serve the main UI
void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

// Return current motor state as JSON
void handleState() {
  String json = "{\"running\":";
  json += motorRunning ? "true" : "false";
  json += "}";
  server.send(200, "application/json", json);
}

// Toggle the motor on or off
void handleToggle() {
  motorRunning = !motorRunning;
  Serial.print("Motor toggled via WiFi: ");
  Serial.println(motorRunning ? "ON" : "OFF");
  handleState(); // reply with new state
}

// 404 fallback
void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(500);

  // Connect to WiFi
  Serial.printf("\nConnecting to %s", ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - startAttempt > 15000) {
      Serial.println("\nFailed to connect. Check credentials and restart.");
      while (true) delay(1000);
    }
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected!");
  Serial.print("Open this URL in your browser: http://");
  Serial.println(WiFi.localIP());

  // Register routes
  server.on("/",       HTTP_GET,  handleRoot);
  server.on("/state",  HTTP_GET,  handleState);
  server.on("/toggle", HTTP_POST, handleToggle);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Web server started.");

  // Motor speed
  myStepper.setSpeed(5); // 5 RPM
}

// ---------------------------------------------------------------------------
// Loop
// ---------------------------------------------------------------------------
void loop() {
  // Handle any incoming HTTP requests
  server.handleClient();

  if (motorRunning) {
    Serial.println("Clockwise");
    myStepper.step(stepsPerRevolution);

    // Service HTTP requests between steps so the server stays responsive
    server.handleClient();
    if (!motorRunning) return;

    Serial.println("Counter-clockwise");
    myStepper.step(-stepsPerRevolution);

    server.handleClient();
  }
}
```

Here's a breakdown of how it works and how to use it:

---

## How It Works

The ESP32-C3 connects to your WiFi network and hosts a small **web server on port 80**. Any device on the same network can open the IP address in a browser and hit a single **Toggle Motor** button.

### Routes

| Method | Path | Purpose |
|--------|------|---------|
| `GET` | `/` | Serves the web UI |
| `GET` | `/state` | Returns `{"running": true/false}` |
| `POST` | `/toggle` | Flips the motor on/off |

The UI **polls `/state` every second**, so if you open it on two devices at once they'll both stay in sync.

---

## Setup Steps

1. **Update your credentials** at the top of the file:
```/Users/rhysturner/Development/ESF/Robotics/Stepper/stepper_wifi.ino#L8-9
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

2. **Upload** to the ESP32-C3 via the Arduino IDE.
3. **Open the Serial Monitor** at `115200` baud — it will print the IP address once connected, e.g. `http://192.168.1.42`.
4. Open that URL in any browser on the same network and use the toggle button.

---

## Required Libraries

Both come bundled with the **ESP32 board package** (no manual install needed):
- `WiFi.h`
- `WebServer.h`

Make sure you have the **Seeed Studio XIAO ESP32-C3** (or generic ESP32-C3) board selected in `Tools → Board`.