// Test of a full context save/restore in a naked ISR.
// The LED toggles every 0.5 s from the ISR, while loop() keeps counting.
// If the counter prints correctly (100000, 200000, ...), the interrupted
// code's registers are restored perfectly every time.
// Experiment: swap two pops in RESTORE_CONTEXT and watch the counter break.

#define SAVE_CONTEXT() asm volatile( \
  "push r0        \n" \
  "in   r0, 0x3F  \n" \
  "cli            \n" \
  "push r0        \n" \
  "push r1        \n" \
  "clr  r1        \n" \
  "push r2  \n push r3  \n push r4  \n push r5  \n" \
  "push r6  \n push r7  \n push r8  \n push r9  \n" \
  "push r10 \n push r11 \n push r12 \n push r13 \n" \
  "push r14 \n push r15 \n push r16 \n push r17 \n" \
  "push r18 \n push r19 \n push r20 \n push r21 \n" \
  "push r22 \n push r23 \n push r24 \n push r25 \n" \
  "push r26 \n push r27 \n push r28 \n push r29 \n" \
  "push r30 \n push r31 \n" \
)

#define RESTORE_CONTEXT() asm volatile( \
  "pop r31 \n pop r30 \n" \
  "pop r29 \n pop r28 \n pop r27 \n pop r26 \n" \
  "pop r25 \n pop r24 \n pop r23 \n pop r22 \n" \
  "pop r21 \n pop r20 \n pop r19 \n pop r18 \n" \
  "pop r17 \n pop r16 \n pop r15 \n pop r14 \n" \
  "pop r13 \n pop r12 \n pop r11 \n pop r10 \n" \
  "pop r9  \n pop r8  \n pop r7  \n pop r6  \n" \
  "pop r5  \n pop r4  \n pop r3  \n pop r2  \n" \
  "pop r1         \n" \
  "pop r0         \n" \
  "out 0x3F, r0   \n" \
  "pop r0         \n" \
)

ISR(TIMER1_COMPA_vect, ISR_NAKED) {
  SAVE_CONTEXT();
  asm volatile("sbi 0x03, 5");   // toggle LED (write 1 to PINB bit 5)
  RESTORE_CONTEXT();
  asm volatile("reti");          // naked ISR: we must return ourselves
}

uint32_t counter = 0;
uint32_t sincePrint = 0;

void setup() {
  Serial.begin(115200);
  DDRB |= (1 << PB5);

  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 7811;                          // 0.5 s
  TCCR1B |= (1 << WGM12);
  TCCR1B |= (1 << CS12) | (1 << CS10);   // prescaler 1024
  TIMSK1 |= (1 << OCIE1A);
}

void loop() {
  counter++;
  sincePrint++;
  if (sincePrint == 100000) {
    sincePrint = 0;
    Serial.println(counter);
  }
}
