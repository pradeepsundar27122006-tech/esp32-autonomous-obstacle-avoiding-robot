// TEST 04: Motor direction and stopping test
// Left motor:  IN1 = GPIO 25, IN2 = GPIO 33
// Right motor: IN3 = GPIO 5,  IN4 = GPIO 18
// ENA/ENB jumpers stay ON (no PWM). Lift the robot so the wheels spin in the air.

#define IN1_PIN 25
#define IN2_PIN 33
#define IN3_PIN 5
#define IN4_PIN 18

// If a wheel turns the wrong way for "forward", change false to true for that motor.
const bool LEFT_INVERT  = false;
const bool RIGHT_INVERT = false;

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

void moveForward()  { setLeft(1);  setRight(1);  Serial.println("FORWARD"); }
void moveBackward() { setLeft(-1); setRight(-1); Serial.println("BACKWARD"); }
void turnLeft()     { setLeft(-1); setRight(1);  Serial.println("TURN LEFT (pivot)"); }
void turnRight()    { setLeft(1);  setRight(-1); Serial.println("TURN RIGHT (pivot)"); }
void stopMotors()   { setLeft(0);  setRight(0);  Serial.println("STOP"); }

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);
  stopMotors();
  Serial.println();
  Serial.println("=== TEST 04: DIRECTION TEST ===");
  Serial.println("Robot should be lifted so wheels spin in the air.");
  delay(4000);
}

void loop() {
  moveForward();  delay(2000);
  stopMotors();   delay(2000);
  moveBackward(); delay(2000);
  stopMotors();   delay(2000);
  turnLeft();     delay(1500);
  stopMotors();   delay(2000);
  turnRight();    delay(1500);
  stopMotors();   delay(4000);
}
