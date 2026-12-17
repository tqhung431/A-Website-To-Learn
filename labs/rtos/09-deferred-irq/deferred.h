/* deferred.h — Lab 4.2: an interrupt signals a task; four ways to pass the events on. */
#ifndef DEFERRED_H
#define DEFERRED_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"

/* IRQ 30 has no device on AN385: main.c triggers it from software (NVIC_STIR). */
#define EVENT_IRQn         30
#define EVENT_IRQHandler   IRQ30_Handler
#define EVENT_IRQ_PRIORITY 6 /* must not be more urgent than configMAX_SYSCALL_INTERRUPT_PRIORITY (5) */

enum method {
	M_BINARY,      /* binary semaphore */
	M_COUNTING,    /* counting semaphore */
	M_NOTIFY_ONE,  /* task notification, ulTaskNotifyTake(pdFALSE, ...): one event per call */
	M_NOTIFY_ALL,  /* task notification, ulTaskNotifyTake(pdTRUE, ...): every pending event */
};

extern volatile enum method method; /* which one main.c is testing now */
extern TaskHandle_t handler;        /* the task that handles the events */

/* Yours (deferred.c). */
void events_setup(void);     /* create what the methods need; set up the IRQ in the NVIC */
uint32_t wait_events(void);  /* in the handler task: block until there is work; return how many events */
/* and void EVENT_IRQHandler(void): signal the handler the current way, then portYIELD_FROM_ISR */

#endif /* DEFERRED_H */
