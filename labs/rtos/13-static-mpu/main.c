/* main.c — Lab 6.2 (given): a recursive task, first shallow, then too deep. */
#include "FreeRTOS.h"
#include "task.h"

#include "memory.h"
#include "mps2.h"

static struct task_mem runner_mem, deep_mem;
static TaskHandle_t runner;
static volatile int depth;
static volatile uint32_t sink;

/* Each level keeps 24 words on the stack, alive across the call to the next level. */
static __attribute__((noinline, noipa)) uint32_t recurse(int n)
{
	volatile uint32_t frame[24];
	uint32_t r;

	for (int i = 0; i < 24; i++)
		frame[i] = (uint32_t)(n + i);
	r = n ? recurse(n - 1) : 0;
	__asm__ volatile("" : : "r"(frame) : "memory"); /* the frame is still needed here */
	return r + frame[n % 24];
}

static void deep_task(void *arg)
{
	(void)arg;
	sink = recurse(depth);
	xTaskNotifyGive(runner);
	vTaskSuspend(NULL);
}

/* A write to the guard ends up here, at the very instruction that made it. */
void MemManage_Handler(void)
{
	uint32_t cfsr = SCB_CFSR, addr = SCB_MMFAR;
	uint32_t bottom = (uint32_t)pvTaskGetThreadLocalStoragePointer(NULL, 0);

	uart_puts("MemManage fault in task '");
	uart_puts(pcTaskGetName(NULL));
	uart_puts("': ");
	if ((cfsr & 0x80) && bottom && addr >= bottom && addr < bottom + GUARD_BYTES)
		uart_puts("an access inside its stack guard (stack overflow)\n");
	else
		uart_puts("not in its guard\n");
	semihost_exit(0);
}

static void run_deep(int n)
{
	TaskHandle_t t;
	UBaseType_t spare;

	depth = n;
	t = task_create_static(deep_task, "deep", 2, &deep_mem);
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
	spare = uxTaskGetStackHighWaterMark(t);
	uart_puts("recurse(");
	uart_putdec((uint32_t)n);
	uart_puts(") returned; ");
	uart_puts(spare > 64 ? "more than 64 words never used\n" : "close to the guard\n");
	vTaskDelete(t);
}

static void runner_task(void *arg)
{
	(void)arg;
	uart_puts("everything static: ");
	uart_putdec(sizeof(struct task_mem));
	uart_puts(" bytes per task, reserved at link time; no heap in this build\n");
	run_deep(2);
	run_deep(20);
	uart_puts("recurse(20) was not caught\n");
	semihost_exit(1);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 6.2: static allocation and an MPU stack guard\n");
	mpu_init();
	runner = task_create_static(runner_task, "runner", 3, &runner_mem);
	vTaskStartScheduler();
	return 1;
}
