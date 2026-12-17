#include <stdint.h>

/* Symbols from mps2.ld: they are addresses, so only take their address. */
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;

/*
 * TODO (Lab 0.1). Runs before main(), before any global variable can be trusted.
 *
 * 1. Copy .data: the words from _sidata (initial values in flash) to _sdata .. _edata
 *    (the variables in RAM).
 * 2. Zero .bss: every word from _sbss to _ebss.
 *
 * Use plain loops over uint32_t pointers. Don't call memcpy/memset: the C library
 * may itself rely on initialised globals.
 */
void startup_init_memory(void)
{
}
