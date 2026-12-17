#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

#include "memory.h"
#include "mps2.h"

/*
 * TODO (Lab 6.2, step 2). With configSUPPORT_STATIC_ALLOCATION the kernel asks YOU for the
 * memory of the tasks it creates itself. Give it static buffers: a StaticTask_t and a
 * stack of configMINIMAL_STACK_SIZE words for the idle task, and the same (with
 * configTIMER_TASK_STACK_DEPTH) for the timer task.
 */
void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack, configSTACK_DEPTH_TYPE *words)
{
	*tcb = NULL;
	*stack = NULL;
	*words = 0;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **tcb, StackType_t **stack, configSTACK_DEPTH_TYPE *words)
{
	*tcb = NULL;
	*stack = NULL;
	*words = 0;
}

/*
 * TODO (Lab 6.2, step 3). xTaskCreateStatic(fn, name, STACK_WORDS, NULL, prio,
 * mem->stack, &mem->tcb), then store mem->stack in thread-local slot 0
 * (vTaskSetThreadLocalStoragePointer) so stack_guard_switch can find it.
 */
TaskHandle_t task_create_static(TaskFunction_t fn, const char *name, UBaseType_t prio,
				struct task_mem *mem)
{
	(void)fn;
	(void)name;
	(void)prio;
	(void)mem;
	return NULL;
}

/* TODO (Lab 6.2, step 4): SCB_SHCSR |= SHCSR_MEMFAULTENA; MPU_CTRL = ENABLE | PRIVDEFENA. */
void mpu_init(void)
{
}

/*
 * TODO (Lab 6.2, step 5). Region 0: MPU_RNR = 0; then
 * - stack_bottom == NULL: MPU_RASR = 0 (region off);
 * - else MPU_RBAR = stack_bottom, MPU_RASR = XN (bit 28) | AP 0b101 (bits 24-26:
 *   privileged read-only) | C (bit 17) | SIZE 4 (bits 1-5: 2^(4+1) = 32 bytes) | ENABLE.
 * Runs inside the scheduler: a few register writes, nothing else.
 */
void stack_guard_switch(void *stack_bottom)
{
	(void)stack_bottom;
}
