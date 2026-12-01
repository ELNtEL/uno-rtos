// RTOS v0: cooperative scheduler driven by a 1 ms Timer1 tick.
// Tasks are function pointers in an array of structs.
// The ISR only counts ticks; loop() runs the tasks.
// pendingTicks is protected by a critical section (no lost ticks).

typedef void (*TaskFn)();

typedef struct {
  TaskFn   fn;
  uint16_t period;    // run every N ms
  uint16_t counter;   // ms since last run
} Task;

volatile uint8_t pendingTicks = 0;
uint32_t tick = 0;

ISR(TIMER1_COMPA_vect) {
  pendingTicks++;
}

void taskA() { Serial.println("A"); }
void taskB() { Serial.println("B"); }
void taskC() { Serial.println("C"); }

void runTasks(Task *list, int len) {
  for (int i = 0; i < len; i++) {
    list[i].counter += 1;
    if (list[i].counter == list[i].period) {
      list[i].fn();
      list[i].counter = 0;
    }
  }
}

Task tasks[3] = {
  {taskA, 1000, 0},
  {taskB, 1500, 0},
  {taskC, 2500, 0},
};

void setup() {
  Serial.begin(115200);

  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 249;                          // 16 MHz / 64 = 250000/s -> 1 ms = 250 counts

  TCCR1B |= (1 << WGM12);                // CTC mode
  TCCR1B |= (1 << CS11) | (1 << CS10);   // prescaler 64, start
  TIMSK1 |= (1 << OCIE1A);
}

void loop() {
  while (true) {
    noInterrupts();                      // critical section start
    uint8_t has = pendingTicks;
    if (has > 0) pendingTicks--;
    interrupts();                        // critical section end

    if (has == 0) break;

    tick++;
    runTasks(tasks, 3);
  }
}
