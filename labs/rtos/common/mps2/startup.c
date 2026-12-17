#include <stdint.h>

/* Symbols from mps2.ld: they are addresses, so only take their address. */
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;

void startup_init_memory(void)
{
	const uint32_t *src = &_sidata; /* initial values, stored in flash */
	uint32_t *dst = &_sdata;        /* where the program expects them, in RAM */

	while (dst < &_edata)
		*dst++ = *src++;
	for (dst = &_sbss; dst < &_ebss; dst++)
		*dst = 0;
}
