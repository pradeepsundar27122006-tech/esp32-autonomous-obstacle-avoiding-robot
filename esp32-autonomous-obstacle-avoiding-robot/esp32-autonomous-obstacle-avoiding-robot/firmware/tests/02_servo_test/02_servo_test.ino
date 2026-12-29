// TEST 02: SG90 scanning servo test
// Signal on GPIO 13. Servo power comes from the 5 V buck converter, NOT from the ESP32.
// Requires the "ESP32Servo" library.

#include <ESP32Servo.h>

#define SERVO_PIN    13
#define SERVO_MIN_US 500
#define SERVO_MAX_US 2400

Servo scanServo;

void moveServo(int angle, const char* label) {
  angle = constrain(angle, 10, 170);   // stay away from the end stops
  Serial.print("Moving to ");
  Serial.print(angle);
  Serial.print(" deg  (");
  Serial.print(label);
  Serial.println(")");
  scanServo.write(angle);
  delay(1000);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("=== TEST 02: SG90 SERVO TEST ===");

  ESP32PWM::allocateTimer(0);
  scanServo.setPeriodHertz(50);
  scanServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  moveServo(90, "centre");
  delay(1000);
}

void loop() {
  Serial.println("--- Position test ---");
  moveServo(90,  "centre");
  moveServo(150, "left?");
  moveServo(90,  "centre");
  moveServo(30,  "right?");
  moveServo(90,  "centre");

  Serial.println("--- Slow sweep 30 -> 150 -> 30 ---");
  for (int a = 30; a <= 150; a += 2) { scanServo.write(a); delay(20); }
  for (int a = 150; a >= 30; a -= 2) { scanServo.write(a); delay(20); }

  Serial.println("Cycle complete. Pausing 3 seconds.");
  delay(3000);
}
