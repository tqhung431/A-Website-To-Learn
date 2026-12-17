#include "work.h"

#include "mps2.h"

static uint32_t iters_per_ms;

static void spin(uint32_t n)
{
	for (volatile uint32_t i = 0; i < n; i++)
		;
}

void work_calibrate(void)
{
	const uint32_t n = 20000;
	uint32_t elapsed;

	SYST_RVR = 0x00ffffff; /* largest reload: about 0.67 s at 25 MHz */
	SYST_CVR = 0;
	SYST_CSR = 0x5;        /* CPU clock, enabled, no interrupt */
	spin(n);
	elapsed = 0x00ffffff - SYST_CVR;
	SYST_CSR = 0;
	iters_per_ms = (uint32_t)((uint64_t)n * (MPS2_SYSCLK_HZ / 1000) / elapsed);
}

void work_ms(uint32_t ms)
{
	while (ms--)
		spin(iters_per_ms);
}
