/*
 * Motion-Activated Servo Control (MG996R)
 * 
 * Description:
 *   Reads input from a PIR motion sensor. When motion is detected, 
 *   an MG996R servo rotates to 90 degrees, waits 1 second, and returns 
 *   to 0 degrees. A status LED remains continuously illuminated.
 * 
 * Hardware Connections:
 *   - MG996R Servo Signal -> Pin D9
 *   - MG996R Servo VCC    -> External 5V-6V Power Supply (2A+)
 *   - MG996R Servo GND    -> External PSU GND & Arduino GND (Common Ground)
 *   - PIR Sensor OUT      -> Pin D2
 *   - PIR Sensor VCC/GND  -> Arduino 5V / GND
 *   - Status LED (+)      -> Pin D13 (via 220 Ohm resistor)
 *   - Status LED (-)      -> Arduino GND
 */

#include <Servo.h>

Servo myServo;

// Pin definitions
const int SERVO_PIN = 9;
const int PIR_PIN   = 2;
const int LED_PIN   = 13;

// Servo angle and timing settings
const int START_ANGLE  = 0;
const int TARGET_ANGLE = 90;
const int HOLD_TIME_MS = 1000;
const int COOLDOWN_MS  = 500;

void setup() {
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);

  // Turn on the status LED permanently
  digitalWrite(LED_PIN, HIGH);

  // Attach servo with extended pulse width for full range on MG996R
  myServo.attach(SERVO_PIN, 500, 2500);
  myServo.write(START_ANGLE);
  delay(1000); // Allow servo to reach initial position
}

void loop() {
  int motionState = digitalRead(PIR_PIN);

  if (motionState == HIGH) {
    myServo.write(TARGET_ANGLE); // Rotate to 90 degrees
    delay(HOLD_TIME_MS);         // Hold position for 1 second

    myServo.write(START_ANGLE);  // Return to 0 degrees
    delay(COOLDOWN_MS);          // Wait for servo to settle before next trigger
  }
}
