// rtos.h - tiny preemptive RTOS for the ATmega328P (Arduino Uno)
//
// Usage:
//   1. Create tasks with rtosCreateTask() in setup().
//   2. Call rtosStart() last. It never returns.
//
// Rules:
//   - Every task is an infinite loop and must never return.
//   - User task priorities are 1..255 (higher = more important).
//     Priority 0 is reserved for the internal idle task.
//   - High-priority tasks must block (taskDelay / mutex wait) regularly,
//     otherwise lower-priority tasks starve.
//   - taskDelay / taskYield / mutexLock only work after rtosStart().
//   - Timer1 is used for the 10 ms scheduler tick. Don't use it elsewhere.

#ifndef RTOS_H
#define RTOS_H

#include <Arduino.h>

#define RTOS_MAX_TASKS 8      // includes the idle task
#define RTOS_TICK_MS   10

typedef void (*TaskFn)();
typedef volatile uint8_t Mutex;   // 0 = free, 1 = taken

void     rtosCreateTask(TaskFn fn, uint8_t priority, uint8_t *stack, uint16_t stackSize);
void     rtosStart();
uint8_t  rtosTaskCount();

void     taskDelay(uint16_t ms);
void     taskYield() __attribute__((naked));

void     mutexLock(Mutex *m);
void     mutexUnlock(Mutex *m);

uint16_t stackFree(uint8_t taskId);   // bytes never touched on that task's stack

#endif
