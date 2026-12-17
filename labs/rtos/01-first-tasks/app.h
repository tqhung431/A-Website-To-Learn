/* app.h — Lab 0.2. */
#ifndef APP_H
#define APP_H

#include <stdint.h>

void app_start(void);  /* yours: create the tasks (called before the scheduler starts) */

/* Given (main.c). */
void log_event(const char *what, uint32_t n); /* "[  1000 ms] what n" */
void busy_ms(uint32_t ms);                     /* burn CPU for ms ticks, like real work */
void finish(void) __attribute__((noreturn));   /* print "done" and end the QEMU run */

#endif /* APP_H */
