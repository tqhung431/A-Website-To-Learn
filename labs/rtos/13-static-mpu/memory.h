/* memory.h — Lab 6.2: static allocation, and an MPU guard under every task's stack. */
#ifndef MEMORY_H
#define MEMORY_H

#include "FreeRTOS.h"
#include "task.h"

#define STACK_WORDS 192 /* every task in this lab gets 768 bytes of stack ... */
#define GUARD_BYTES 32  /* ... the lowest 32 of which are the guard: never written */

/* Everything one task needs, reserved at link time. The guard needs 32-byte alignment. */
struct task_mem {
	StackType_t stack[STACK_WORDS] __attribute__((aligned(GUARD_BYTES)));
	StaticTask_t tcb;
};

/* Yours (memory.c). */
TaskHandle_t task_create_static(TaskFunction_t fn, const char *name, UBaseType_t prio,
				struct task_mem *mem);
void mpu_init(void);                        /* enable MemManage faults and the MPU */
void stack_guard_switch(void *stack_bottom); /* region 0 = 32 read-only bytes at stack_bottom; NULL: off */
/* and vApplicationGetIdleTaskMemory, vApplicationGetTimerTaskMemory */

#endif /* MEMORY_H */
