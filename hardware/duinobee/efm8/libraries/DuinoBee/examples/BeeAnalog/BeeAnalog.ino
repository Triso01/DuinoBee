// P1.0 (A8) zwischen GND und VDD. TX an P0.4, RX an P0.5.
void setup() {
  Serial.begin(115200);
  Serial.println("DuinoBee / ADC");
}

void loop() {
  int sample = analogRead(A8);
  Serial.print("A8 = ");
  Serial.printNumber(sample);
  Serial.println("");
  delay(250);
}
