#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"

#include "memory.h"
#include "mps2.h"

static StaticTask_t idle_tcb, timer_tcb;
static StackType_t idle_stack[configMINIMAL_STACK_SIZE];
static StackType_t timer_stack[configTIMER_TASK_STACK_DEPTH];

void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack, configSTACK_DEPTH_TYPE *words)
{
	*tcb = &idle_tcb;
	*stack = idle_stack;
	*words = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **tcb, StackType_t **stack, configSTACK_DEPTH_TYPE *words)
{
	*tcb = &timer_tcb;
	*stack = timer_stack;
	*words = configTIMER_TASK_STACK_DEPTH;
}

TaskHandle_t task_create_static(TaskFunction_t fn, const char *name, UBaseType_t prio,
				struct task_mem *mem)
{
	TaskHandle_t t = xTaskCreateStatic(fn, name, STACK_WORDS, NULL, prio, mem->stack, &mem->tcb);

	vTaskSetThreadLocalStoragePointer(t, 0, mem->stack);
	return t;
}

void mpu_init(void)
{
	SCB_SHCSR |= SHCSR_MEMFAULTENA;                  /* MemManage, not HardFault */
	MPU_CTRL = MPU_CTRL_ENABLE | MPU_CTRL_PRIVDEFENA; /* outside our region: the usual map */
	__asm__ volatile("dsb\n isb" ::: "memory");
}

void stack_guard_switch(void *stack_bottom)
{
	MPU_RNR = 0;
	if (!stack_bottom) {
		MPU_RASR = 0;
		return;
	}
	MPU_RBAR = (uint32_t)stack_bottom;
	MPU_RASR = (1u << 28)  /* XN: never execute */
		 | (5u << 24)  /* AP 0b101: privileged read-only */
		 | (1u << 17)  /* C: normal, cacheable memory like the rest of SRAM */
		 | (4u << 1)   /* SIZE 4: 2^(4+1) = 32 bytes */
		 | 1u;         /* enable */
}
