#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "deferred.h"

static SemaphoreHandle_t binary, counting;

void events_setup(void)
{
	binary = xSemaphoreCreateBinary();
	counting = xSemaphoreCreateCounting(32, 0);
	NVIC_IPR8(EVENT_IRQn) = EVENT_IRQ_PRIORITY << (8 - configPRIO_BITS);
	NVIC_ISER(0) = 1u << EVENT_IRQn;
}

/* Short and fixed: record that something happened, let a task do the work. */
void EVENT_IRQHandler(void)
{
	BaseType_t woken = pdFALSE;

	switch (method) {
	case M_BINARY:
		xSemaphoreGiveFromISR(binary, &woken);
		break;
	case M_COUNTING:
		xSemaphoreGiveFromISR(counting, &woken);
		break;
	case M_NOTIFY_ONE:
	case M_NOTIFY_ALL:
		vTaskNotifyGiveFromISR(handler, &woken);
		break;
	}
	portYIELD_FROM_ISR(woken);
}

uint32_t wait_events(void)
{
	switch (method) {
	case M_BINARY:
		xSemaphoreTake(binary, portMAX_DELAY);
		return 1;
	case M_COUNTING:
		xSemaphoreTake(counting, portMAX_DELAY);
		return 1;
	case M_NOTIFY_ONE:
		ulTaskNotifyTake(pdFALSE, portMAX_DELAY);
		return 1;
	case M_NOTIFY_ALL:
		return ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
	}
	return 0;
}
