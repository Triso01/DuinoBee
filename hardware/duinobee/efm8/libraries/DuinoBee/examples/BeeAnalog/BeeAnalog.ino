// Keep P1.0 (A8) between GND and VDD. TX on P0.4, RX on P0.5.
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
