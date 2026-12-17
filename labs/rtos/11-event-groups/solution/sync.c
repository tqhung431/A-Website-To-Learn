#include "FreeRTOS.h"
#include "event_groups.h"

#include "sync.h"

void subsystem_ready(EventBits_t bit)
{
	xEventGroupSetBits(boot_events, bit);
}

EventBits_t wait_for_boot(TickType_t timeout)
{
	return xEventGroupWaitBits(boot_events, READY_ALL,
				   pdFALSE, /* leave the bits set */
				   pdTRUE,  /* wait for ALL of them, not any */
				   timeout);
}

void barrier(EventBits_t my_bit)
{
	/* Set my bit, wait for all, and clear them all for the next round — atomically. */
	xEventGroupSync(barrier_events, my_bit, WORKERS_ALL, portMAX_DELAY);
}
