#include <Stepper.h>

// Define the number of steps per revolution for your motor.
// The 28BYJ-48 motor with a ULN2003 driver typically has 2048 steps per revolution.
const int stepsPerRevolution = 2048;

// Initialize the Stepper library on pins 2, 3, 4, and 5:
Stepper myStepper(stepsPerRevolution, 2, 4, 3, 5); // Note pin order may need adjusting based on motor wiring

void setup() {
  // Initialize serial communication for debugging
  Serial.begin(115200);
  // Set the motor speed (RPM)
  myStepper.setSpeed(5); // 5 RPM
}

void loop() {
  // Step one revolution in one direction:
  Serial.println("Clockwise");
  myStepper.step(stepsPerRevolution);
  delay(1000); // Wait for a second

  // Step one revolution in the other direction:
  Serial.println("Counter-clockwise");
  myStepper.step(-stepsPerRevolution);
  delay(1000); // Wait for another second
}
