// Button between P0.2 and GND. LED on P1.4.
void setup() {
  pinMode(P0_2, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, digitalRead(P0_2) == LOW);
}
