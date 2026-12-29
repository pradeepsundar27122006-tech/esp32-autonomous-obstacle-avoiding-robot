// TEST 01: ESP32 board test
// Prints chip info and blinks the on-board LED (GPIO 2 on most DevKit boards)

#define LED_PIN 2

int blinkCount = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(LED_PIN, OUTPUT);

  Serial.println();
  Serial.println("=== TEST 01: ESP32 BOARD TEST ===");
  Serial.print("Chip model       : "); Serial.println(ESP.getChipModel());
  Serial.print("Chip revision    : "); Serial.println(ESP.getChipRevision());
  Serial.print("CPU cores        : "); Serial.println(ESP.getChipCores());
  Serial.print("CPU frequency MHz: "); Serial.println(ESP.getCpuFreqMHz());
  Serial.print("Flash size bytes : "); Serial.println(ESP.getFlashChipSize());
  Serial.print("Free heap bytes  : "); Serial.println(ESP.getFreeHeap());
  Serial.println("=================================");
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  Serial.print("Blink #"); Serial.print(++blinkCount); Serial.println("  LED ON");
  delay(500);
  digitalWrite(LED_PIN, LOW);
  Serial.println("          LED OFF");
  delay(500);
}
