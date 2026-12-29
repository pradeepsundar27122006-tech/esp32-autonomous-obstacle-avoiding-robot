# ESP32 Autonomous Obstacle-Avoiding Robot

[![Platform](https://img.shields.io/badge/platform-ESP32-blue)](https://www.espressif.com/en/products/socs/esp32)
[![Framework](https://img.shields.io/badge/framework-Arduino-00979D)](https://www.arduino.cc/)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

A fully autonomous two-wheel robot car built around an **ESP32**. It drives forward on its own, detects obstacles with a servo-mounted **HC-SR04** ultrasonic sensor, scans left and right, and turns towards the side with more free space. There is no remote control, no Bluetooth and no Wi-Fi control: power it on and it explores.

<img width="561" height="850" alt="Screenshot 2026-12-29 235828" src="https://github.com/user-attachments/assets/93589e50-37ca-478f-b9c4-b0847b1df2c6" />

---

## Features

- Starts driving automatically a few seconds after power-on
- Continuous front-distance monitoring with a median filter to reject noisy readings
- Servo-based left/right scanning when an obstacle is detected
- Automatic direction choice (more free space wins)
- Anti-oscillation logic: it does not flip-flop between directions when both sides are similar
- Stuck detection and a recovery manoeuvre (back up and turn around)
- Sensor-timeout handling, with a safe full stop if the sensor stops responding
- Serial Monitor debug output at 115200 baud
- Differential steering (no steering servo needed)

## How it works

```
flowchart TD
    A[Power on, 3 s start delay] --> B[Measure front distance]
    B --> C{Obstacle closer than 25 cm?}
    C -- No --> D[Drive forward]
    D --> B
    C -- Yes --> E[Stop and back up slightly]
    E --> F{3 obstacles within 4 s?}
    F -- Yes --> H[Recovery: reverse and turn about 180 degrees]
    F -- No --> G[Scan left and right]
    G --> I{Both sides blocked?}
    I -- Yes --> H
    I -- No --> J[Turn towards the side with more space]
    H --> B
    J --> B
```

Details of the decision logic are in [docs/algorithm.md](docs/algorithm.md).

## Hardware

| Qty | Part | Notes |
|---|---|---|
| 1 | ESP32 DevKit (ESP32-WROOM-32) | Main controller |
| 1 | HC-SR04 ultrasonic sensor | Distance measurement |
| 1 | SG90 micro servo | Rotates the ultrasonic sensor |
| 1 | L298N motor driver | Drives both motors |
| 2 | TT DC geared motors + wheels | Differential drive |
| 1 | Caster or ball wheel | Front support |
| 2 | 18650 Li-ion cells + holder | 7.4 V pack |
| 1 | LM2596 buck converter | Set to 5.0 V for ESP32, servo, sensor |
| 1 | 1 kΩ and 1 × 2 kΩ resistor | ECHO voltage divider |
| 1 | Power switch | Main on/off |
| - | Chassis, jumper wires | |

Full list: [hardware/BOM.md](hardware/BOM.md)

## Pinout

| Function | ESP32 pin | Connects to |
|---|---|---|
| Left motor direction | GPIO 25 | L298N IN1 |
| Left motor direction | GPIO 33 | L298N IN2 |
| Right motor direction | GPIO 5 | L298N IN3 |
| Right motor direction | GPIO 18 | L298N IN4 |
| Scan servo signal | GPIO 13 | SG90 signal wire |
| Ultrasonic trigger | GPIO 26 | HC-SR04 TRIG |
| Ultrasonic echo | GPIO 27 | HC-SR04 ECHO through a 1k/2k divider |

The L298N **ENA** and **ENB** jumper caps stay on, so the motors run at a fixed speed. The L298N 5V pin is not used.

> The HC-SR04 ECHO pin outputs 5 V. **Never connect it directly to an ESP32 pin.** Use the divider: ECHO → 1 kΩ → GPIO 27, and GPIO 27 → 2 kΩ → GND.

Full wiring tables and diagram: [docs/wiring.md](docs/wiring.md)

## Power

```
2x18650 (7.4 V) ─► Switch ─┬─► L298N 12V ──► motors
                           └─► LM2596 buck (5.0 V) ─┬─► ESP32 VIN
                                                    ├─► Servo
                                                    └─► HC-SR04 VCC
All grounds joined (battery -, buck, L298N, ESP32, servo, sensor)
```

Motors run from the battery through the L298N. The electronics run from a separate regulated 5 V rail, which keeps motor current spikes from resetting the ESP32. See [docs/power.md](docs/power.md).

## Getting started

1. **Install** the Arduino IDE and add ESP32 board support (Boards Manager → "esp32" by Espressif).
2. **Install the library** *ESP32Servo* (Library Manager).
3. **Build the circuit** following [docs/wiring.md](docs/wiring.md). Set the buck converter to 5.0 V with a multimeter *before* connecting the ESP32.
4. **Run the test sketches** in `firmware/tests/` in order (see [docs/testing.md](docs/testing.md)).
5. **Open** `firmware/obstacle_avoiding_robot/obstacle_avoiding_robot.ino`, select your ESP32 board and port, and upload with the battery switched **off** (USB only).
6. **Unplug USB**, switch on the battery, and place the robot on the floor.

> Never power the ESP32 from USB and from the 5 V rail at the same time.

## Code 
```
// ESP32 AUTONOMOUS OBSTACLE-AVOIDING ROBOT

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
// Set to true if that side's wheel runs backwards for "forward" (from Stage 5).
const bool LEFT_INVERT  = false;
const bool RIGHT_INVERT = false;

// ---------------- SERVO ----------------
#define SERVO_MIN_US    500
#define SERVO_MAX_US    2400
#define ANGLE_CENTRE    90
#define ANGLE_LEFT      150   // swap with ANGLE_RIGHT if your Stage 9 test needed it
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

void stopMotors()   { setLeft(0);  setRight(0); }
void moveForward()  { setLeft(1);  setRight(1); }
void moveBackward() { setLeft(-1); setRight(-1); }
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
  for (int i = 1; i < good; i++) {            // simple sort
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

  // A failed reading is treated as blocked, the safe choice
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
```

## Calibration

The main settings are at the top of the sketch:

| Setting | Default | Purpose |
|---|---|---|
| `LEFT_INVERT`, `RIGHT_INVERT` | `false` | Flip a wheel that spins the wrong way |
| `ANGLE_LEFT`, `ANGLE_RIGHT` | 150, 30 | Swap if left and right are reversed |
| `FRONT_STOP_CM` | 25 | Obstacle stop distance |
| `BLOCKED_CM` | 20 | A side below this counts as blocked |
| `TURN_90_MS` | 450 | Pivot time for about 90 degrees (tune on your floor) |

More in [docs/calibration.md](docs/calibration.md).

## Repository layout

```
.
├── firmware/
│   ├── obstacle_avoiding_robot/   Main autonomous sketch
│   └── tests/                     Step-by-step hardware test sketches
├── docs/                          Wiring, power, algorithm, testing, troubleshooting
├── hardware/                      Bill of materials
├── CHANGELOG.md
├── CONTRIBUTING.md
└── LICENSE
```

## Known limitations

- A single ultrasonic sensor can miss thin objects (chair legs), soft surfaces, and surfaces at steep angles.
- The robot cannot see to the sides or rear while driving, so backing up is blind.
- Fixed motor speed (ENA/ENB jumpers fitted), so it cannot slow down near obstacles.
- Turn angle is timed, not measured, so it depends on battery level and floor surface.

## Roadmap

- [ ] PWM speed control on ENA/ENB (slow down near obstacles)
- [ ] Two side-facing ultrasonic or ToF sensors
- [ ] IMU (gyro) for accurate turn angles
- [ ] Bumper switch as a last-resort collision sensor
- [ ] Battery-voltage monitoring
- [ ] Custom PCB

## License

Released under the [MIT License](LICENSE).
