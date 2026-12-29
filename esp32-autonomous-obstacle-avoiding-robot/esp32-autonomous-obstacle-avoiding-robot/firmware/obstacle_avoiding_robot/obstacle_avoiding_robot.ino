/*
 * ESP32 Autonomous Obstacle-Avoiding Robot
 * ----------------------------------------
 * Differential-drive robot with a servo-mounted HC-SR04 ultrasonic sensor.
 * Fully autonomous: no remote control, no Bluetooth, no Wi-Fi.
 *
 * Motors:  Left  IN1 = GPIO 25, IN2 = GPIO 33
 *          Right IN3 = GPIO 5,  IN4 = GPIO 18   (ENA/ENB jumpers fitted, fixed speed)
 * Servo:   signal = GPIO 13
 * HC-SR04: TRIG = GPIO 26, ECHO = GPIO 27 (through a 1k/2k voltage divider)
 *
 * Requires the "ESP32Servo" library.
 */

#include <ESP32Servo.h>

// ---------------- PINS ----------------
#define IN1_PIN   25
#define IN2_PIN   33
#define IN3_PIN   5
#define IN4_PIN   18
#define SERVO_PIN 13
#define TRIG_PIN  26
#define ECHO_PIN  27

// ---------------- MOTOR DIRECTION FIX ----------------
// Set to true if that side's wheel runs backwards for "forward".
const bool LEFT_INVERT  = false;
const bool RIGHT_INVERT = false;

// ---------------- SERVO ----------------
#define SERVO_MIN_US    500
#define SERVO_MAX_US    2400
#define ANGLE_CENTRE    90
#define ANGLE_LEFT      150   // swap with ANGLE_RIGHT if left/right are reversed
#define ANGLE_RIGHT     30
#define SERVO_SETTLE_MS 500

// ---------------- DISTANCE SETTINGS ----------------
#define ECHO_TIMEOUT_US 25000UL
#define MAX_SAMPLES     7
#define MIN_VALID_CM    2.0
#define MAX_VALID_CM    400.0
#define FRONT_STOP_CM   25.0   // stop if something is closer than this
#define BLOCKED_CM      20.0   // a side with less space than this is "blocked"
#define FLIP_MARGIN_CM  10.0   // sides closer than this are "too close to call"

// ---------------- TIMING (calibrate on the floor) ----------------
#define TURN_90_MS          450    // time for roughly a 90 degree pivot
#define TURN_EXTRA_MS       150    // extra turn added for each repeated obstacle
#define BACKUP_MS           300
#define RECOVERY_BACKUP_MS  700
#define STUCK_WINDOW_MS     4000   // obstacles closer together than this count as "stuck"
#define STUCK_LIMIT         3
#define START_DELAY_MS      3000

// ---------------- STATE ----------------
Servo scanServo;
char lastTurn = 0;               // 'L', 'R' or 0
unsigned long lastTurnMs = 0;
unsigned long lastEventMs = 0;
int stuckCount = 0;
int noEchoCount = 0;
int scanFailStreak = 0;

// ================= MOTOR CONTROL =================
// dir: 1 = forward, -1 = backward, 0 = stop
void setLeft(int dir) {
  if (LEFT_INVERT) dir = -dir;
  digitalWrite(IN1_PIN, dir == 1);
  digitalWrite(IN2_PIN, dir == -1);
}

void setRight(int dir) {
  if (RIGHT_INVERT) dir = -dir;
  digitalWrite(IN3_PIN, dir == 1);
  digitalWrite(IN4_PIN, dir == -1);
}

void stopMotors()     { setLeft(0);  setRight(0); }
void moveForward()    { setLeft(1);  setRight(1); }
void moveBackward()   { setLeft(-1); setRight(-1); }
void turnLeftPivot()  { setLeft(-1); setRight(1); }
void turnRightPivot() { setLeft(1);  setRight(-1); }

void turnDirection(char dir, unsigned long ms) {
  Serial.print("TURN ");
  Serial.print(dir == 'L' ? "LEFT " : "RIGHT ");
  Serial.print(ms);
  Serial.println(" ms");
  if (dir == 'L') turnLeftPivot(); else turnRightPivot();
  delay(ms);
  stopMotors();
  delay(200);
  lastTurn = dir;
  lastTurnMs = millis();
}

// ================= ULTRASONIC =================
// One raw reading in cm, or -1 if there was no valid echo.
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

// Median of several readings. Returns -1 if most readings failed.
float readDistance(int samples) {
  if (samples > MAX_SAMPLES) samples = MAX_SAMPLES;
  float v[MAX_SAMPLES];
  int good = 0;
  for (int i = 0; i < samples; i++) {
    float d = readOnce();
    if (d > 0) v[good++] = d;
    delay(30);
  }
  if (good < (samples / 2 + 1)) return -1.0;
  for (int i = 1; i < good; i++) {            // simple insertion sort
    float key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return v[good / 2];
}

// ================= SERVO SCANNING =================
float scanAt(int angle) {
  scanServo.write(angle);
  delay(SERVO_SETTLE_MS);
  return readDistance(5);
}

// ================= SAFETY =================
void fatalStop(const char* reason) {
  stopMotors();
  scanServo.write(ANGLE_CENTRE);
  while (true) {
    Serial.print("!! STOPPED: ");
    Serial.println(reason);
    delay(2000);
  }
}

// ================= RECOVERY =================
// Used when both sides are blocked or the robot keeps hitting the same place.
void recoveryManoeuvre() {
  Serial.println(">> RECOVERY: back up and turn around");
  stopMotors();
  delay(200);
  moveBackward();
  delay(RECOVERY_BACKUP_MS);
  stopMotors();
  delay(200);
  char dir = (lastTurn == 'R') ? 'L' : 'R';   // turn the opposite way to last time
  turnDirection(dir, TURN_90_MS * 2);          // about 180 degrees
  stuckCount = 0;
}

// ================= OBSTACLE DECISION =================
void handleObstacle() {
  stopMotors();
  delay(200);

  unsigned long now = millis();
  if (now - lastEventMs < STUCK_WINDOW_MS) stuckCount++; else stuckCount = 1;
  lastEventMs = now;
  Serial.print("OBSTACLE. Events in a row: ");
  Serial.println(stuckCount);

  if (stuckCount >= STUCK_LIMIT) {
    recoveryManoeuvre();
    return;
  }

  // Back up a little so the sensor has room to scan
  moveBackward();
  delay(BACKUP_MS);
  stopMotors();
  delay(150);

  float rawLeft  = scanAt(ANGLE_LEFT);
  float rawRight = scanAt(ANGLE_RIGHT);
  scanServo.write(ANGLE_CENTRE);
  delay(SERVO_SETTLE_MS);

  Serial.print("Left: ");
  if (rawLeft < 0) Serial.print("no echo"); else Serial.print(rawLeft, 1);
  Serial.print("   Right: ");
  if (rawRight < 0) Serial.println("no echo"); else Serial.println(rawRight, 1);

  // If both scans fail several times in a row, the sensor is probably faulty
  if (rawLeft < 0 && rawRight < 0) {
    scanFailStreak++;
    if (scanFailStreak >= 3) fatalStop("sensor not reading, check wiring and 5V");
  } else {
    scanFailStreak = 0;
  }

  // A failed reading is treated as blocked (the safe choice)
  float left  = (rawLeft  < 0) ? 0 : rawLeft;
  float right = (rawRight < 0) ? 0 : rawRight;

  if (left < BLOCKED_CM && right < BLOCKED_CM) {
    Serial.println("Both sides blocked");
    recoveryManoeuvre();
    return;
  }

  // Pick the side with more space
  float diff = left - right;
  char choice;
  if (fabsf(diff) < FLIP_MARGIN_CM && lastTurn != 0 && (millis() - lastTurnMs) < STUCK_WINDOW_MS) {
    choice = lastTurn;            // too close to call: keep the last direction (no flip-flopping)
  } else if (diff > 0) {
    choice = 'L';
  } else {
    choice = 'R';
  }

  unsigned long turnMs = TURN_90_MS + (unsigned long)(stuckCount - 1) * TURN_EXTRA_MS;
  turnDirection(choice, turnMs);
}

// ================= SETUP =================
void setup() {
  // Set the motor pins to a safe stopped state first
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);
  stopMotors();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  Serial.begin(115200);
  delay(500);

  ESP32PWM::allocateTimer(0);
  scanServo.setPeriodHertz(50);
  scanServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  scanServo.write(ANGLE_CENTRE);

  Serial.println();
  Serial.println("=== AUTONOMOUS OBSTACLE-AVOIDING ROBOT ===");
  Serial.print("Starting in ");
  Serial.print(START_DELAY_MS / 1000);
  Serial.println(" seconds. Place the robot on the floor.");
  delay(START_DELAY_MS);
}

// ================= MAIN LOOP =================
void loop() {
  float front = readDistance(3);

  if (front < 0) noEchoCount++; else noEchoCount = 0;

  Serial.print("Front: ");
  if (front < 0) Serial.println("no echo");
  else { Serial.print(front, 1); Serial.println(" cm"); }

  bool obstacle = (front > 0 && front < FRONT_STOP_CM) || (noEchoCount >= 3);

  if (obstacle) {
    noEchoCount = 0;
    handleObstacle();
  } else {
    moveForward();
  }
}
