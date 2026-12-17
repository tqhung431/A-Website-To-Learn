/* app.h — Lab 5.1: three software timers — debounce, heartbeat, watchdog. */
#ifndef APP_H
#define APP_H

#include <stdint.h>

#include "FreeRTOS.h"

#include "mps2.h"

#define DEBOUNCE_MS  10 /* the button must be quiet this long before its level counts */
#define HEARTBEAT_MS 50 /* the heartbeat timer fires this often, forever */
#define WATCHDOG_MS  30 /* the worker must kick the watchdog at least this often */

/* Given (main.c). */
extern volatile int button_level;      /* 0 or 1: what the "GPIO pin" reads right now */
extern volatile uint32_t heartbeats;   /* yours to increment, in the heartbeat callback */
void log_event(const char *what);      /* never blocks: safe in a timer callback */

/* Yours (timers.c). */
void timers_start(void);               /* create the three timers; start heartbeat and watchdog */
void button_changed_from_isr(void);    /* called by the button ISR on every edge */
void watchdog_kick(void);              /* called by the worker task */

#endif /* APP_H */
