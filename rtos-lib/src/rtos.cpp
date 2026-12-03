// rtos.cpp - implementation of the tiny preemptive RTOS (ATmega328P)

#include "rtos.h"

// ---------------------------------------------------------------------------
// Context save / restore: r0, SREG, r1..r31 (33 bytes) on the current stack
// ---------------------------------------------------------------------------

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

// ---------------------------------------------------------------------------
// Task Control Block
// ---------------------------------------------------------------------------

typedef struct {
  volatile uint16_t sp;          // saved stack pointer
  uint8_t          *stack;       // the task's stack array (owned by the user)
  uint16_t          stackSize;
  volatile uint16_t sleepTicks;  // ticks left while BLOCKED
  volatile uint8_t  state;       // READY or BLOCKED
  uint8_t           priority;    // higher = more important, idle = 0
} TCB;

static TCB tcb[RTOS_MAX_TASKS];
static volatile uint8_t current = 0;
static uint8_t numTasks  = 0;
static uint8_t idleIndex = 0;

static uint8_t idleStack[80];

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

// Build a stack that looks like the task was interrupted at its first line:
// [task address][r0][SREG][r1..r31]. The rest is filled with 0xAA
// so stackFree() can measure how deep the task ever went.
static uint16_t initStack(TCB *t, TaskFn task) {
  for (uint16_t i = 0; i < t->stackSize; i++) {
    t->stack[i] = 0xAA;
  }

  uint8_t *p = &t->stack[t->stackSize - 1];
  uint16_t addr = (uint16_t)task;

  *p-- = addr & 0xFF;          // return address, low byte
  *p-- = (addr >> 8) & 0xFF;   // return address, high byte
  *p-- = 0;                    // r0
  *p-- = 0x80;                 // SREG: interrupts enabled
  for (uint8_t i = 1; i <= 31; i++) {
    *p-- = 0;                  // r1..r31
  }
  return (uint16_t)p;          // starting SP
}

// Highest-priority READY task wins; equal priorities take turns
// (search starts after the current task, and only a strictly higher
// priority replaces the best one found so far).
static void pickNext() {
  uint8_t best = idleIndex;
  uint8_t bestPrio = 0;
  uint8_t i = current;

  for (uint8_t n = 0; n < numTasks; n++) {
    i++;
    if (i >= numTasks) i = 0;
    if (tcb[i].state == READY && tcb[i].priority > bestPrio) {
      best = i;
      bestPrio = tcb[i].priority;
    }
  }
  current = best;
}

// Called on every real timer tick: count down sleeping tasks.
static void updateSleep() {
  for (uint8_t i = 0; i < numTasks; i++) {
    if (tcb[i].state == BLOCKED) {
      tcb[i].sleepTicks--;
      if (tcb[i].sleepTicks == 0) {
        tcb[i].state = READY;
      }
    }
  }
}

// Runs only when every other task is blocked. Sleeps the CPU (Idle mode)
// until the next interrupt.
static void taskIdle() {
  SMCR &= ~((1 << SM2) | (1 << SM1) | (1 << SM0));   // Idle mode
  SMCR |= (1 << SE);                                  // sleep enable
  while (1) {
    asm volatile("sleep");
  }
}

static void startFirstTask() __attribute__((naked));
static void startFirstTask() {
  SP = tcb[current].sp;
  RESTORE_CONTEXT();
  asm volatile("reti");          // jumps into the first task, never returns
}

// ---------------------------------------------------------------------------
// Scheduler tick: every 10 ms (Timer1, CTC, prescaler 64, OCR1A = 2499)
// ---------------------------------------------------------------------------

ISR(TIMER1_COMPA_vect, ISR_NAKED) {
  SAVE_CONTEXT();
  tcb[current].sp = SP;
  updateSleep();
  pickNext();
  SP = tcb[current].sp;
  RESTORE_CONTEXT();
  asm volatile("reti");
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void rtosCreateTask(TaskFn fn, uint8_t priority, uint8_t *stack, uint16_t stackSize) {
  if (numTasks >= RTOS_MAX_TASKS - 1) return;   // keep one slot for idle
  if (priority == 0) priority = 1;               // 0 is reserved for idle

  TCB *t = &tcb[numTasks];
  t->stack      = stack;
  t->stackSize  = stackSize;
  t->priority   = priority;
  t->state      = READY;
  t->sleepTicks = 0;
  t->sp         = initStack(t, fn);
  numTasks++;
}

void rtosStart() {
  // 1. create the idle task in the last used slot
  idleIndex = numTasks;
  TCB *t = &tcb[idleIndex];
  t->stack      = idleStack;
  t->stackSize  = sizeof(idleStack);
  t->priority   = 0;
  t->state      = READY;
  t->sleepTicks = 0;
  t->sp         = initStack(t, taskIdle);
  numTasks++;

  // 2. Timer1: 10 ms tick
  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = 2499;                                        // 16 MHz / 64 / 2500 = 100 Hz
  TCCR1B |= (1 << WGM12) | (1 << CS11) | (1 << CS10);   // CTC, prescaler 64
  TIMSK1 |= (1 << OCIE1A);

  // 3. start with the highest-priority task
  current = idleIndex;
  pickNext();
  startFirstTask();             // never returns
}

uint8_t rtosTaskCount() {
  return numTasks;
}

void taskYield() __attribute__((naked));
void taskYield() {
  SAVE_CONTEXT();
  tcb[current].sp = SP;
  pickNext();
  SP = tcb[current].sp;
  RESTORE_CONTEXT();
  asm volatile("reti");
}

void taskDelay(uint16_t ms) {
  uint16_t ticks = ms / RTOS_TICK_MS;
  if (ticks == 0) ticks = 1;

  noInterrupts();
  tcb[current].sleepTicks = ticks;
  tcb[current].state = BLOCKED;
  interrupts();

  taskYield();
}

void mutexLock(Mutex *m) {
  while (1) {
    noInterrupts();
    if (*m == 0) {
      *m = 1;
      interrupts();
      return;
    }
    interrupts();
    // Taken: sleep one tick instead of yielding, so a lower-priority
    // owner gets the CPU and can release it.
    taskDelay(RTOS_TICK_MS);
  }
}

void mutexUnlock(Mutex *m) {
  *m = 0;
}

uint16_t stackFree(uint8_t taskId) {
  if (taskId >= numTasks) return 0;
  uint16_t n = 0;
  while (n < tcb[taskId].stackSize && tcb[taskId].stack[n] == 0xAA) {
    n++;
  }
  return n;
}
