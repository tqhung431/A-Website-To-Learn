/* lock.h — Lab 3.1: one shared resource, guarded by a binary semaphore or a mutex. */
#ifndef LOCK_H
#define LOCK_H

#include "FreeRTOS.h"
#include "semphr.h"

enum lock_kind { LOCK_BINARY_SEMAPHORE, LOCK_MUTEX };

struct use_stats {
	TickType_t waited;               /* ticks spent waiting in xSemaphoreTake */
	UBaseType_t prio_before_release; /* the caller's priority just before it gave the lock back */
};

/* Yours (lock.c). */
SemaphoreHandle_t lock_create(enum lock_kind kind);
void use_shared(SemaphoreHandle_t lock, unsigned hold_ms, struct use_stats *st);

#endif /* LOCK_H */
