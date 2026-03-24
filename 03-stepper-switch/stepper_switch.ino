#include <Stepper.h>

// Define the number of steps per revolution for your motor.
// The 28BYJ-48 motor with a ULN2003 driver typically has 2048 steps per revolution.
const int stepsPerRevolution = 2048;

// Pin for the on/off switch
// Connect one side of the switch to this pin, the other side to GND.
const int switchPin = 6;

// Initialize the Stepper library on pins 2, 3, 4, and 5:
Stepper myStepper(stepsPerRevolution, 2, 4, 3, 5); // Note pin order may need adjusting based on motor wiring

bool motorRunning = false;
bool lastSwitchState = HIGH; // Assumes INPUT_PULLUP (HIGH = open/off)

void setup() {
  // Initialize serial communication for debugging
  Serial.begin(115200);

  // Set the motor speed (RPM)
  myStepper.setSpeed(5); // 5 RPM

  // Configure the switch pin with internal pull-up resistor
  // This means: switch OPEN = HIGH, switch CLOSED (pressed) = LOW
  pinMode(switchPin, INPUT_PULLUP);

  Serial.println("Stepper Switch Control Ready");
  Serial.println("Press the switch to toggle the motor ON/OFF");
}

void loop() {
  bool currentSwitchState = digitalRead(switchPin);

  // Detect a falling edge (HIGH -> LOW), meaning the switch was just pressed
  if (lastSwitchState == HIGH && currentSwitchState == LOW) {
    motorRunning = !motorRunning; // Toggle motor state

    if (motorRunning) {
      Serial.println("Motor ON");
    } else {
      Serial.println("Motor OFF");
    }

    delay(50); // Simple debounce delay
  }

  lastSwitchState = currentSwitchState;

  // Only run the motor if it is toggled ON
  if (motorRunning) {
    Serial.println("Clockwise");
    myStepper.step(stepsPerRevolution);
    delay(500);

    // Check switch again mid-cycle so we can stop promptly
    currentSwitchState = digitalRead(switchPin);
    if (lastSwitchState == HIGH && currentSwitchState == LOW) {
      motorRunning = false;
      lastSwitchState = currentSwitchState;
      Serial.println("Motor OFF");
      delay(50);
      return;
    }
    lastSwitchState = currentSwitchState;

    Serial.println("Counter-clockwise");
    myStepper.step(-stepsPerRevolution);
    delay(500);
  }
}