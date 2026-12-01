// Blink the onboard LED (pin 13 = PB5) using registers only.
// No pinMode / digitalWrite.

void setup() {
  DDRB |= (1 << PB5);      // pin 13 = output
}

void loop() {
  PORTB ^= (1 << PB5);     // toggle the LED
  delay(500);
}
