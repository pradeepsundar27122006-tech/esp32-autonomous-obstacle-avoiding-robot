// TEST 05: Left / centre / right scan with distance
// Servo signal = GPIO 13, TRIG = GPIO 26, ECHO = GPIO 27 (1k/2k divider)
// Requires the "ESP32Servo" library.

#include <ESP32Servo.h>

#define SERVO_PIN 13
#define TRIG_PIN  26
#define ECHO_PIN  27

#define SERVO_MIN_US 500
#define SERVO_MAX_US 2400

#define ANGLE_CENTRE 90
#define ANGLE_LEFT   150   // swap with ANGLE_RIGHT if left/right come out reversed
#define ANGLE_RIGHT  30

#define ECHO_TIMEOUT_US 25000UL
#define NUM_SAMPLES     5
#define MIN_VALID_CM    2.0
#define MAX_VALID_CM    400.0
#define SERVO_SETTLE_MS 500

Servo scanServo;

float readOnce() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(4);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (duration == 0) return -1.0;
  float cm = duration * 0.0343 / 2.0;
  if (cm < MIN_VALID_CM || cm > MAX_VALID_CM) return -1.0;
  return cm;
}

float readDistanceCm() {
  float v[NUM_SAMPLES];
  int good = 0;
  for (int i = 0; i < NUM_SAMPLES; i++) {
    float d = readOnce();
    if (d > 0) v[good++] = d;
    delay(30);
  }
  if (good < (NUM_SAMPLES / 2 + 1)) return -1.0;
  for (int i = 1; i < good; i++) {
    float key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return v[good / 2];
}

float scanAt(int angle) {
  scanServo.write(angle);
  delay(SERVO_SETTLE_MS);
  return readDistanceCm();
}

void printDistance(const char* label, int angle, float d) {
  Serial.print(label);
  Serial.print(" (");
  Serial.print(angle);
  Serial.print(" deg): ");
  if (d < 0) Serial.println("no valid echo");
  else { Serial.print(d, 1); Serial.println(" cm"); }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  ESP32PWM::allocateTimer(0);
  scanServo.setPeriodHertz(50);
  scanServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  scanServo.write(ANGLE_CENTRE);

  Serial.println();
  Serial.println("=== TEST 05: LEFT / CENTRE / RIGHT SCAN ===");
  delay(1000);
}

void loop() {
  float left   = scanAt(ANGLE_LEFT);
  float centre = scanAt(ANGLE_CENTRE);
  float right  = scanAt(ANGLE_RIGHT);

  printDistance("LEFT  ", ANGLE_LEFT,   left);
  printDistance("CENTRE", ANGLE_CENTRE, centre);
  printDistance("RIGHT ", ANGLE_RIGHT,  right);

  if (left > 0 && right > 0) {
    if (left > right)      Serial.println("More space: LEFT");
    else if (right > left) Serial.println("More space: RIGHT");
    else                   Serial.println("Equal space");
  } else {
    Serial.println("Cannot compare: a reading failed");
  }
  Serial.println("-------------------------");
  scanServo.write(ANGLE_CENTRE);
  delay(1500);
}
