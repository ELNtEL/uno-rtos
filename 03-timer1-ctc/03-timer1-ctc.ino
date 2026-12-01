// Blink the LED every 0.5 s using Timer1 in CTC mode.
// loop() is empty: the hardware timer does the timing.
// 16 MHz / 1024 = 15625 counts/s -> 0.5 s = 7812 counts -> OCR1A = 7811

ISR(TIMER1_COMPA_vect) {
  PORTB ^= (1 << PB5);
}

void setup() {
  DDRB |= (1 << PB5);

  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 7811;

  TCCR1B |= (1 << WGM12);                // CTC mode
  TCCR1B |= (1 << CS12) | (1 << CS10);   // prescaler 1024, start
  TIMSK1 |= (1 << OCIE1A);               // enable compare A interrupt
}

void loop() {
}
