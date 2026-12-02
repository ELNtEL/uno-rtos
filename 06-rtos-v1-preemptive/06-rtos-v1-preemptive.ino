// RTOS v1.1: preemptive round-robin between N tasks on the ATmega328P.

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
#define READY   0
#define BLOCKED 1
#define STACK_SIZE 160
#define NUM_TASKS  5


typedef struct {
  uint16_t sp;                 // saved stack pointer
  uint8_t  stack[STACK_SIZE];
  uint16_t sleepTicks;
  uint8_t state;
  uint8_t priority;
    // this task's own stack
} TCB;

TCB tcb[NUM_TASKS];
volatile uint8_t current = 0;
void pickNext() {
  uint8_t best = 3;          
  uint8_t bestPrio = 0;
  uint8_t i = current;

  for (uint8_t n = 0; n < NUM_TASKS; n++) {
    i++;                                
    if (i >= NUM_TASKS) i = 0;           

    if (tcb[i].state == READY && tcb[i].priority > bestPrio) {
      best = i;                        
      bestPrio = tcb[i].priority;
    }
  }

  current = best;
}
void updateSleep() {
  for (uint8_t i = 0; i < NUM_TASKS; i++) {
    if (tcb[i].state == BLOCKED) {
      tcb[i].sleepTicks--;
      if (tcb[i].sleepTicks == 0) {
        tcb[i].state = READY;
      }
    }
  }
}


void taskYield() __attribute__((naked));
void taskYield() {
  SAVE_CONTEXT();
  tcb[current].sp = SP;
  
  pickNext();
 
  TCNT1 = 0;                  // reset for full time
  SP = tcb[current].sp;
  RESTORE_CONTEXT();
  asm volatile("reti");
}
void taskDelay(uint16_t ms){
  uint16_t ticks = ms / 10;
  if(ticks == 0) ticks = 1;
  noInterrupts();
  tcb[current].sleepTicks =  ticks;

  tcb[current].state =  BLOCKED;
  interrupts();
  taskYield();

}





// mutex init 
volatile uint8_t serialMutex = 0;
void lock(volatile uint8_t *m) {
  while (1) {
    noInterrupts();
    if (*m == 0 ) {
      *m =1;
      interrupts();
      return;
    }
    interrupts();   
    taskYield();
  }

}
void unlock(volatile uint8_t *m){
  *m =0;
}




void taskA() {
  DDRB |= (1 << PB5);
  while (1) {
    PINB = (1 << PB5);          // toggle the LED
    taskDelay(500);
  }
}

void taskB(){
  while(1){
    lock(&serialMutex);
    Serial.println("BBBBBBBBBBBBBBBBBBBBBB");
    unlock(&serialMutex);
    taskDelay(1000);

  
}}
void taskC(){
  while(1){
    lock(&serialMutex);
    Serial.println("CCCCCCCCCCCCCCCCCCCCCC");
    unlock(&serialMutex);
    taskDelay(1500);

  
}}


void taskIdle(){

  SMCR |= (1 << SE);
  SMCR &= ~(1 << SM0);
  SMCR &= ~(1 << SM1);
  SMCR &= ~(1 << SM2);
  while(1){
    asm volatile("sleep");
  }
}
// ---------- RTOS core ----------

uint16_t initStack(TCB *t, void (*task)()) {
  for(int i = 0; i < STACK_SIZE; i++){
    t->stack[i] = 0xAA;
  }
  uint8_t *p = &t->stack[STACK_SIZE - 1];
  uint16_t addr = (uint16_t)task;
  *p-- = addr & 0xFF;          // return address, low byte
  *p-- = (addr >> 8) & 0xFF;   // return address, high byte
  *p-- = 0;                    // r0
  *p-- = 0x80;                 // SREG (I bit set)
  for (int i = 1; i <= 31; i++) {
    *p-- = 0;                  // r1..r31
  }
  return (uint16_t)p;
}
uint16_t stackFree(TCB *t) {
  uint16_t freespace = 0;
  while (freespace < STACK_SIZE && t->stack[freespace] == 0xAA) {
    freespace++;
  }
  return freespace;
}

void taskMonitor(){
  while(1){
    lock(&serialMutex);
      for(int i=0; i < NUM_TASKS;i++){
        Serial.print("task");

        Serial.print(i);
        Serial.print("free");
        Serial.println(stackFree(&tcb[i]));

      }

      unlock(&serialMutex);
      taskDelay(2000);     
      
    }
  }


ISR(TIMER1_COMPA_vect, ISR_NAKED) {
  SAVE_CONTEXT();
  tcb[current].sp = SP;
  updateSleep();
  pickNext();        // save the running task's SP
 
  SP = tcb[current].sp;        // switch to the next task's stack
  RESTORE_CONTEXT();
  asm volatile("reti");
}

void startFirstTask() __attribute__((naked));
void startFirstTask() {
  SP = tcb[0].sp;              // load task A's stack
  RESTORE_CONTEXT();
  asm volatile("reti");        // jumps into task A, never returns
}

void setup() {
  Serial.begin(115200);

  tcb[0].sp = initStack(&tcb[0], taskA);
  tcb[1].sp = initStack(&tcb[1], taskB);
  tcb[2].sp = initStack(&tcb[2], taskC);
  tcb[3].sp = initStack(&tcb[3], taskIdle);
  tcb[4].sp = initStack(&tcb[4], taskMonitor);
  tcb[0].priority = 2;
  tcb[1].priority = 1;
  tcb[2].priority = 1;
  tcb[3].priority = 0;
  tcb[4].priority = 3;

  

  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 2499;                                        // 10 ms, prescaler 64
  TCCR1B |= (1 << WGM12) | (1 << CS11) | (1 << CS10);
  TIMSK1 |= (1 << OCIE1A);

  startFirstTask();
}

void loop() {
  // never reached
}