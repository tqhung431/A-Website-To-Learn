#include "FreeRTOS.h"
#include "event_groups.h"

#include "sync.h"

/* TODO (Lab 5.2, step 2): set this subsystem's bit in boot_events. */
void subsystem_ready(EventBits_t bit)
{
	(void)bit;
}

/*
 * TODO (Lab 5.2, step 3): wait until ALL of READY_ALL are set in boot_events, or the
 * timeout passes. Do not clear the bits on exit (others may look at them later).
 * Return the bits xEventGroupWaitBits returns: the caller compares them with READY_ALL.
 */
EventBits_t wait_for_boot(TickType_t timeout)
{
	(void)timeout;
	return 0;
}

/*
 * TODO (Lab 5.2, step 4): set my_bit in barrier_events and wait for WORKERS_ALL, as one
 * atomic operation (xEventGroupSync), so that the bits are cleared for the next round.
 */
void barrier(EventBits_t my_bit)
{
	(void)my_bit;
}
