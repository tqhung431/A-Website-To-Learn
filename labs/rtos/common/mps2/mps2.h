/* mps2.h — registers of QEMU mps2-an385 used by the RTOS labs. */
#ifndef MPS2_H
#define MPS2_H

#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))

/* CMSDK APB UART0 (ARM DDI 0479). QEMU prints its output on the -serial device. */
#define UART0_BASE    0x40004000u
#define UART_DATA     REG32(UART0_BASE + 0x000)
#define UART_STATE    REG32(UART0_BASE + 0x004) /* bit 0: TX buffer full */
#define UART_CTRL     REG32(UART0_BASE + 0x008) /* bit 0: TX enable, bit 1: RX enable */
#define UART_BAUDDIV  REG32(UART0_BASE + 0x010) /* must be >= 16 */
#define UART_STATE_TXFULL (1u << 0)
#define UART_CTRL_TXEN    (1u << 0)

/* SysTick (ARMv7-M architecture reference manual, B3.3). */
#define SYST_CSR REG32(0xE000E010) /* bit 0 ENABLE, bit 1 TICKINT, bit 2 CLKSOURCE (CPU clock) */
#define SYST_RVR REG32(0xE000E014) /* reload value: counts RVR..0, so period = RVR + 1 */
#define SYST_CVR REG32(0xE000E018) /* current value; any write clears it */

#define MPS2_SYSCLK_HZ 25000000u /* the AN385 FPGA image runs the CPU at 25 MHz */

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_puthex(uint32_t v);  /* 0x%08x */
void uart_putdec(uint32_t v);

/* Ends the QEMU run with an exit code, through Arm semihosting (SYS_EXIT). */
void semihost_exit(int code) __attribute__((noreturn));

#endif /* MPS2_H */
