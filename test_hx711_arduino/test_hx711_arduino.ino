#define DT_PIN  0
#define SCK_PIN 1

void setup() {
  Serial.begin(115200);
  pinMode(DT_PIN, INPUT);
  pinMode(SCK_PIN, OUTPUT);
  digitalWrite(SCK_PIN, LOW);
  delay(500);
  Serial.println("=== TEST HX711 ARDUINO (ESP32-C3-DevKitM-1) ===");
}

void loop() {
  if (digitalRead(DT_PIN) == LOW) {
    long count = 0;
    for (int i = 0; i < 24; i++) {
      digitalWrite(SCK_PIN, HIGH);
      delayMicroseconds(1);
      count = (count << 1) | digitalRead(DT_PIN);
      digitalWrite(SCK_PIN, LOW);
      delayMicroseconds(1);
    }
    // Xung thu 25 (Channel A, Gain 128)
    digitalWrite(SCK_PIN, HIGH);
    delayMicroseconds(1);
    digitalWrite(SCK_PIN, LOW);

    if (count & 0x800000) {
      count |= 0xFF000000;
    }
    Serial.print("HX711 OK! Raw = ");
    Serial.println(count);
  } else {
    Serial.println("Chua thay HX711 (DT = HIGH)");
  }
  delay(200);
}
