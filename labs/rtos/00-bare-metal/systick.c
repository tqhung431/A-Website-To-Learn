#include "mps2.h"

/*
 * TODO (Lab 0.1). Make SysTick interrupt hz times per second (registers in mps2.h).
 *
 * The counter runs on the 25 MHz CPU clock and counts down from SYST_RVR to 0, so one
 * period is RVR + 1 cycles. Clear SYST_CVR, then set ENABLE, TICKINT and CLKSOURCE in
 * SYST_CSR.
 */
void systick_start(uint32_t hz)
{
	(void)hz;
}
