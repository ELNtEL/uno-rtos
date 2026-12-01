# uno-rtos

A tiny preemptive RTOS written from scratch for the Arduino Uno (ATmega328P), built step by step.

## Stages

| Folder | What it does |
|---|---|
| `01-blink-registers` | |
| `02-interrupt-int0` | |
| `03-timer1-ctc` | |
| `04-rtos-v0-cooperative` | |
| `05-context-save-test` | |
| `06-rtos-v1-preemptive` | |

## How the context switch works

<!-- Explain in your own words: SP, initStack, SAVE/RESTORE_CONTEXT, why tasks are resumed, not called. -->

## Hardware

- Arduino Uno (ATmega328P, 16 MHz)
- Onboard LED (pin 13 / PB5)
- A jumper wire on pin 2 for stage 02
