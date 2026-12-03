#include <Arduino.h>

void setup() {
  DDRB |= (1 << PB5);
}

void loop() {
  PINB = (1 << PB5);
  delay(500);
}