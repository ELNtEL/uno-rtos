// Toggle the LED on every tap of pin 2 to GND, using the INT0 interrupt.
// Pins and the interrupt are configured with registers (no pinMode / attachInterrupt).
// Software debounce: ignore edges closer than 200 ms.

volatile int presses = 0;
volatile unsigned long lastPress = 0;

ISR(INT0_vect) {
  unsigned long now = millis();
  if (now - lastPress > 200) {
    PORTB ^= (1 << PB5);   // toggle LED
    presses++;
    lastPress = now;
  }
}

void setup() {
  Serial.begin(9600);

  DDRB |= (1 << PB5);      // pin 13 = output
  DDRD &= ~(1 << PD2);     // pin 2 = input
  PORTD |= (1 << PD2);     // pin 2 pull-up on

  EICRA |= (1 << ISC01);   // INT0 on FALLING edge
  EICRA &= ~(1 << ISC00);
  EIMSK |= (1 << INT0);    // enable INT0
}

void loop() {
  Serial.println(presses);
  delay(1000);
}
