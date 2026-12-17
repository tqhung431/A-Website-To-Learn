/* sync.h — Lab 5.2: wait for several things at once with an event group. */
#ifndef SYNC_H
#define SYNC_H

#include "FreeRTOS.h"
#include "event_groups.h"

/* Part 1: boot. Each subsystem sets its bit when it is ready. */
#define READY_FLASH   (1u << 0)
#define READY_SENSOR  (1u << 1)
#define READY_NETWORK (1u << 2)
#define READY_ALL     (READY_FLASH | READY_SENSOR | READY_NETWORK)

/* Part 2: a barrier. Each of the three workers owns one bit. */
#define WORKER_BIT(i) (1u << (i))
#define WORKERS_ALL   (WORKER_BIT(0) | WORKER_BIT(1) | WORKER_BIT(2))

extern EventGroupHandle_t boot_events;    /* created by main.c */
extern EventGroupHandle_t barrier_events; /* created by main.c */

/* Yours (sync.c). */
void subsystem_ready(EventBits_t bit);           /* called by a subsystem's init task */
EventBits_t wait_for_boot(TickType_t timeout);   /* the app: wait for READY_ALL; return the bits seen */
void barrier(EventBits_t my_bit);                /* a worker: return when all three have arrived */

#endif /* SYNC_H */
