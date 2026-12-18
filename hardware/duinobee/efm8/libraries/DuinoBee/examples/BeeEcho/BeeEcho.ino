void setup() {
  Serial.begin(9600);
  Serial.println("DuinoBee");
}

void loop() {
  if (Serial.available()) {
    Serial.write(Serial.read());
  }
}
