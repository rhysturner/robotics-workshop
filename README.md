# ESP32-C3 Robotics Workshop — Stepper Motor Control

A progressive, hands-on workshop using the **Seeed Studio XIAO ESP32-C3** to explore embedded programming, from blinking an LED all the way to controlling a stepper motor over WiFi from any browser on your network.

Each example builds on the last, introducing new concepts one step at a time.

---

## Hardware Requirements

| Component | Details |
|-----------|---------|
| Seeed Studio XIAO ESP32-C3 | Main microcontroller |
| 28BYJ-48 Stepper Motor | 5V, unipolar, 2048 steps/rev |
| ULN2003 Driver Board | Motor driver module |
| Push Button / Tactile Switch | For example 03 |
| LED + 220Ω resistor | For example 01 |
| Jumper wires | Male-to-male and male-to-female |
| USB-C cable | For power and programming |
| Breadboard | For prototyping |

---

## Software Requirements

- [Arduino IDE 2.x](https://www.arduino.cc/en/software)
- **Seeed Studio XIAO ESP32-C3** board package installed via Board Manager

### Installing the ESP32-C3 Board Package

1. Open Arduino IDE and go to `File → Preferences`
2. Add the following URL to **Additional Boards Manager URLs**:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Go to `Tools → Board → Boards Manager`
4. Search for **esp32** and install the package by Espressif Systems
5. Go to `Tools → Board` and select **XIAO_ESP32C3**

---

## Project Structure

```
Stepper/
├── 01-led-blink/
│   └── led-blink.ino       # Blink an LED — Hello World
├── 02-stepper-motor/
│   └── stepper.ino         # Spin a stepper motor continuously
├── 03-stepper-switch/
│   └── stepper_switch.ino  # Toggle motor on/off with a button
└── 04-stepper-wifi/
    └── stepper_wifi.ino    # Control motor from a browser over WiFi
```

> **Arduino IDE note:** The Arduino IDE requires that each `.ino` file lives inside a folder with the **exact same name** as the sketch file. If the IDE complains when opening a sketch, rename the parent folder to match the `.ino` filename (e.g. rename `03-stepper-switch` to `stepper_switch`).

---

## Example 01 — LED Blink

**Concepts:** Digital output, `pinMode`, `digitalWrite`, `delay`

The classic "Hello World" of embedded development. An LED blinks on and off once per second, confirming your toolchain, board selection, and wiring are all working before moving on.

### Wiring

| LED | XIAO ESP32-C3 |
|-----|---------------|
| Anode (+) via 220Ω resistor | D10 |
| Cathode (−) | GND |

> The XIAO ESP32-C3 does not have a `LED_BUILTIN` pin, so an external LED on **D10** is used instead.

### How It Works

```
loop:
  turn LED on   → wait 1 second
  turn LED off  → wait 1 second
  repeat
```

### Key Code

```cpp
const int led = D10;

void setup() {
  pinMode(led, OUTPUT);
}

void loop() {
  digitalWrite(led, HIGH);  // LED on
  delay(1000);
  digitalWrite(led, LOW);   // LED off
  delay(1000);
}
```

---

## Example 02 — Stepper Motor

**Concepts:** Stepper library, motor steps, RPM, serial monitor

Introduces the **28BYJ-48** stepper motor and **ULN2003** driver. The motor continuously rotates one full revolution clockwise, pauses, then rotates one full revolution counter-clockwise — repeating indefinitely.

### Wiring — ULN2003 to XIAO ESP32-C3

| ULN2003 Pin | XIAO ESP32-C3 Pin |
|-------------|-------------------|
| IN1 | D2 (GPIO 2) |
| IN2 | D3 (GPIO 3) |
| IN3 | D4 (GPIO 4) |
| IN4 | D5 (GPIO 5) |
| VCC (+) | 5V |
| GND (−) | GND |

> Connect the 28BYJ-48 motor's JST connector directly into the ULN2003 board socket.

### How It Works

The `Stepper` library handles the low-level coil sequencing. Passing a positive value to `myStepper.step()` rotates clockwise; a negative value rotates counter-clockwise. Speed is set in RPM using `setSpeed()`.

```
loop:
  step +2048  (one full revolution clockwise)    → wait 1 second
  step -2048  (one full revolution counter-CW)   → wait 1 second
  repeat
```

### Key Code

```cpp
const int stepsPerRevolution = 2048;
Stepper myStepper(stepsPerRevolution, 2, 4, 3, 5);

void setup() {
  myStepper.setSpeed(5); // 5 RPM
}

void loop() {
  myStepper.step(stepsPerRevolution);   // Clockwise
  delay(1000);
  myStepper.step(-stepsPerRevolution);  // Counter-clockwise
  delay(1000);
}
```

### Debugging

Open `Tools → Serial Monitor` at **115200 baud** to see `Clockwise` / `Counter-clockwise` printed with each step.

---

## Example 03 — Stepper with Switch

**Concepts:** Digital input, `INPUT_PULLUP`, edge detection, debouncing, state management

Adds a physical push button to toggle the motor on and off. Pressing the button once starts the motor; pressing it again stops it. This example introduces **edge detection** (responding to the moment a button is pressed, not its held state) and **software debouncing** to prevent noisy contacts from triggering multiple toggles.

### Wiring

Stepper + ULN2003 wiring is identical to Example 02. Add the switch:

| Switch Pin | XIAO ESP32-C3 Pin |
|------------|-------------------|
| Pin 1 | D6 (GPIO 6) |
| Pin 2 | GND |

> No external pull-up resistor is needed — the sketch uses `INPUT_PULLUP` to activate the ESP32-C3's built-in pull-up resistor. This means the pin reads **HIGH** when the switch is open, and **LOW** when pressed.

### How It Works

```
loop:
  read switch pin
  if falling edge detected (HIGH → LOW):
    toggle motorRunning state
    wait 50ms (debounce)

  if motorRunning:
    step clockwise  → check switch again mid-cycle
    step counter-CW → check switch again mid-cycle
```

The switch is also checked **between** clockwise and counter-clockwise steps, so the motor responds promptly rather than waiting for a full rotation cycle to complete.

### Key Code

```cpp
const int switchPin = 6;
bool motorRunning = false;
bool lastSwitchState = HIGH;

void loop() {
  bool currentSwitchState = digitalRead(switchPin);

  // Detect a falling edge — button just pressed
  if (lastSwitchState == HIGH && currentSwitchState == LOW) {
    motorRunning = !motorRunning;
    delay(50); // debounce
  }

  lastSwitchState = currentSwitchState;

  if (motorRunning) {
    myStepper.step(stepsPerRevolution);
    // ... mid-cycle switch check ...
    myStepper.step(-stepsPerRevolution);
  }
}
```

---

## Example 04 — Stepper over WiFi

**Concepts:** WiFi networking, HTTP web server, REST API, serving HTML, JSON responses

The most advanced example. The ESP32-C3 connects to your WiFi network and hosts a web server on **port 80**. Any device on the same network (phone, tablet, laptop) can open the board's IP address in a browser and control the motor from a clean web interface — no app install required.

### Wiring

Stepper + ULN2003 wiring is identical to Example 02. No additional components are needed.

### Configuration — Before Uploading

Open `stepper_wifi.ino` and update your WiFi credentials near the top of the file:

```cpp
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

### How It Works

```
setup:
  connect to WiFi → print IP address to Serial Monitor
  register HTTP routes
  start web server

loop:
  handle incoming HTTP requests
  if motorRunning:
    step clockwise  → handle HTTP requests
    step counter-CW → handle HTTP requests
```

`server.handleClient()` is called between every stepper move so the web server stays responsive even while the motor is turning (since `myStepper.step()` is a blocking call).

### Web API Routes

| Method | Path | Description |
|--------|------|-------------|
| `GET` | `/` | Serves the web control UI |
| `GET` | `/state` | Returns `{"running": true}` or `{"running": false}` |
| `POST` | `/toggle` | Toggles the motor on/off, returns new state |

### Using the Web Interface

1. Upload the sketch to your board
2. Open `Tools → Serial Monitor` at **115200 baud**
3. Wait for the board to connect — it will print:
   ```
   WiFi connected!
   Open this URL in your browser: http://192.168.x.x
   ```
4. Open that URL in any browser on the same network
5. Use the **Toggle Motor** button to start and stop the motor

The UI polls `/state` every second, so if you open the page on multiple devices at once they will all stay in sync automatically.

### Required Libraries

Both libraries are bundled with the ESP32 board package — no manual installation needed:

- `WiFi.h`
- `WebServer.h`

---

## Pin Reference Summary

| GPIO | Example 01 | Examples 02–04 | Example 03 |
|------|-----------|-----------------|------------|
| D2 (GPIO 2) | — | ULN2003 IN1 | ULN2003 IN1 |
| D3 (GPIO 3) | — | ULN2003 IN2 | ULN2003 IN2 |
| D4 (GPIO 4) | — | ULN2003 IN3 | ULN2003 IN3 |
| D5 (GPIO 5) | — | ULN2003 IN4 | ULN2003 IN4 |
| D6 (GPIO 6) | — | — | Switch input |
| D10 | LED output | — | — |

---

## Troubleshooting

| Symptom | Likely Cause | Fix |
|---------|-------------|-----|
| Motor does not spin | Wrong pin order in `Stepper()` constructor | Try swapping the middle two pin numbers: `(steps, 2, 3, 4, 5)` |
| Motor vibrates but doesn't rotate | Insufficient power | Power the ULN2003 from the **5V** pin, not 3.3V |
| Motor gets hot when idle | Stepper library holds coils energised | This is normal for the 28BYJ-48; disconnect power when not in use |
| Button triggers multiple times | Switch bounce | Increase the debounce delay from 50ms to 100ms |
| WiFi never connects | Wrong credentials or 5 GHz network | The ESP32-C3 only supports **2.4 GHz** WiFi |
| Can't find the IP address | Serial Monitor not open in time | Press the reset button on the board and watch the Serial Monitor |
| Arduino IDE won't open sketch | Folder name doesn't match `.ino` name | Rename the folder to exactly match the `.ino` filename |

---

## Concepts Glossary

| Term | Meaning |
|------|---------|
| **Steps per revolution** | The number of discrete positions the motor has in one full rotation. The 28BYJ-48 has 2048 steps/rev in half-step mode. |
| **RPM** | Revolutions per minute — how fast the motor spins. Set via `setSpeed()`. |
| **INPUT_PULLUP** | Configures a pin with an internal pull-up resistor, so it reads HIGH by default and LOW when connected to GND. |
| **Edge detection** | Responding only to the transition of a signal (e.g. HIGH→LOW) rather than its steady state. |
| **Debounce** | A short delay or filter applied after a button press to ignore the rapid noise caused by the physical contacts bouncing. |
| **Blocking call** | A function that does not return until it has finished (e.g. `myStepper.step(2048)` runs until all steps are complete). |
| **REST API** | A simple web interface where different URLs and HTTP methods (GET, POST) trigger different actions on a device. |

---

## Further Challenges

Once you have completed all four examples, try extending them:

- **Speed control** — Add a second button or a potentiometer to increase/decrease the motor speed on the fly
- **Step counter** — Track and display the total number of steps taken on the Serial Monitor
- **Direction control** — Add a second button to change the direction of rotation independently of on/off
- **WiFi direction** — Extend example 04 with separate `/clockwise` and `/counter-clockwise` routes and buttons in the UI
- **mDNS** — Use the `ESPmDNS` library so you can reach the board at `http://stepper.local` instead of an IP address

---

## License

This workshop material is provided for educational use. Feel free to modify and share it with your students or team.