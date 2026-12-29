// TEST 03: HC-SR04 ultrasonic sensor test
// TRIG = GPIO 26 (direct), ECHO = GPIO 27 (through a 1k/2k voltage divider)

#define TRIG_PIN 26
#define ECHO_PIN 27

#define ECHO_TIMEOUT_US 25000UL   // 25 ms is about 4.3 m
#define NUM_SAMPLES     5
#define MIN_VALID_CM    2.0
#define MAX_VALID_CM    400.0

int failCount = 0;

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
  if (good < (NUM_SAMPLES / 2 + 1)) { failCount++; return -1.0; }
  failCount = 0;
  for (int i = 1; i < good; i++) {
    float key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return v[good / 2];
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  Serial.println();
  Serial.println("=== TEST 03: HC-SR04 TEST ===");
  Serial.println("Hold a flat object in front of the sensor and move it.");
}

void loop() {
  float d = readDistanceCm();
  if (d < 0) {
    Serial.print("No valid echo (failures in a row: ");
    Serial.print(failCount);
    Serial.println(")");
    if (failCount >= 10) Serial.println("!! SENSOR PROBLEM: check wiring and power");
  } else {
    Serial.print("Distance: ");
    Serial.print(d, 1);
    Serial.println(" cm");
  }
  delay(200);
}
