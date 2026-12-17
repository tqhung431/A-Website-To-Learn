#include "mps2.h"

void systick_start(uint32_t hz)
{
	SYST_RVR = MPS2_SYSCLK_HZ / hz - 1; /* counts RVR, RVR-1, ..., 0: RVR + 1 cycles */
	SYST_CVR = 0;                       /* start a fresh period */
	SYST_CSR = 0x7;                     /* CPU clock, interrupt on wrap, enable */
}
