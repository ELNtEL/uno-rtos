// Demo application for the tiny RTOS.

#include <Arduino.h>
#include "rtos.h"

// Stack sizes based on the watermark measurements:
// simple tasks used ~40 bytes, the monitor (prints numbers) ~82 bytes.
static uint8_t stackLed[96];
static uint8_t stackB[96];
static uint8_t stackC[96];
static uint8_t stackMon[160];

Mutex serialMutex = 0;

void taskLed() {
  DDRB |= (1 << PB5);
  while (1) {
    PINB = (1 << PB5);          // toggle the onboard LED
    taskDelay(500);
  }
}

void taskB() {
  while (1) {
    mutexLock(&serialMutex);
    Serial.println(F("BBBBBBBBBBBBBBBBBBBBBB"));
    mutexUnlock(&serialMutex);
    taskDelay(1000);
  }
}

void taskC() {
  while (1) {
    mutexLock(&serialMutex);
    Serial.println(F("CCCCCCCCCCCCCCCCCCCCCC"));
    mutexUnlock(&serialMutex);
    taskDelay(1500);
  }
}

void taskMonitor() {
  while (1) {
    mutexLock(&serialMutex);
    Serial.println(F("--- stack free (bytes) ---"));
    for (uint8_t i = 0; i < rtosTaskCount(); i++) {
      Serial.print(F("task "));
      Serial.print(i);
      Serial.print(F(": "));
      Serial.println(stackFree(i));
    }
    mutexUnlock(&serialMutex);
    taskDelay(5000);
  }
}

void setup() {
  Serial.begin(115200);

  rtosCreateTask(taskLed,     2, stackLed, sizeof(stackLed));   // task 0
  rtosCreateTask(taskB,       1, stackB,   sizeof(stackB));     // task 1
  rtosCreateTask(taskC,       1, stackC,   sizeof(stackC));     // task 2
  rtosCreateTask(taskMonitor, 3, stackMon, sizeof(stackMon));   // task 3
  // task 4 = idle (created by rtosStart)

  rtosStart();
}

void loop() {
  // never reached
}
