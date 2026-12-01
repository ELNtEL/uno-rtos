// RTOS v1: preemptive round-robin between two tasks on the ATmega328P.
// Each task has its own stack. Every 10 ms, Timer1 fires a naked ISR that:
//   1. saves the running task's registers on its stack (SAVE_CONTEXT)
//   2. stores its SP, switches SP to the other task's stack
//   3. restores the other task's registers (RESTORE_CONTEXT) and reti's into it
// Tasks are never called: they are "resumed" from a stack prepared by initStack().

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

#define STACK_SIZE 160
uint8_t stackA[STACK_SIZE];
uint8_t stackB[STACK_SIZE];

volatile uint16_t savedSP[2];   // each task's saved stack pointer
volatile uint8_t current = 0;   // 0 = task A, 1 = task B

// ---------- tasks: each one is an infinite loop ----------

void taskA() {
  DDRB |= (1 << PB5);
  while (1) {
    PINB = (1 << PB5);          // toggle the LED
    delay(500);
  }
}

void taskB() {
  uint32_t n = 0;
  while (1) {
    Serial.println(n++);
    delay(1000);
  }
}

// ---------- RTOS core ----------

// Build a stack that looks like the task was interrupted at its first line:
// [task address][r0][SREG][r1..r31], written top-down with a fake SP.
uint16_t initStack(uint8_t *stack, void (*task)()) {
  uint8_t *p = &stack[STACK_SIZE - 1];
  uint16_t addr = (uint16_t)task;
  *p-- = addr & 0xFF;          // return address, low byte
  *p-- = (addr >> 8) & 0xFF;   // return address, high byte
  *p-- = 0;                    // r0
  *p-- = 0x80;                 // SREG (I bit set)
  for (int i = 1; i <= 31; i++) {
    *p-- = 0;                  // r1..r31
  }
  return (uint16_t)p;          // the task's starting SP
}

ISR(TIMER1_COMPA_vect, ISR_NAKED) {
  SAVE_CONTEXT();
  savedSP[current] = SP;
  current = 1 - current;
  SP = savedSP[current];
  RESTORE_CONTEXT();
  asm volatile("reti");
}

void startFirstTask() __attribute__((naked));
void startFirstTask() {
  SP = savedSP[0];
  RESTORE_CONTEXT();
  asm volatile("reti");        // jumps into task A, never returns
}

void setup() {
  Serial.begin(115200);

  savedSP[0] = initStack(stackA, taskA);
  savedSP[1] = initStack(stackB, taskB);

  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 2499;                                        // 10 ms with prescaler 64
  TCCR1B |= (1 << WGM12) | (1 << CS11) | (1 << CS10);  // CTC, prescaler 64
  TIMSK1 |= (1 << OCIE1A);

  startFirstTask();
}

void loop() {
  // never reached
}
