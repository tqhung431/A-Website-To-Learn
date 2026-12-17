/* hooks.c — what the RTOS labs do when FreeRTOS reports a fatal problem. */
#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"

void rtos_assert_failed(const char *file, int line)
{
	taskDISABLE_INTERRUPTS();
	uart_puts("\nconfigASSERT failed: ");
	uart_puts(file);
	uart_puts(":");
	uart_putdec((uint32_t)line);
	uart_puts("\n");
	semihost_exit(4);
}

void vApplicationMallocFailedHook(void)
{
	uart_puts("\nout of FreeRTOS heap (configTOTAL_HEAP_SIZE)\n");
	semihost_exit(5);
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
	(void)task;
	uart_puts("\nstack overflow in task ");
	uart_puts(name);
	uart_puts("\n");
	semihost_exit(6);
}
