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

/* CMSDK APB timers (ARM DDI 0479): count down from RELOAD at the system clock. */
#define TIMER0_BASE      0x40000000u
#define TIMER1_BASE      0x40001000u
#define TIMER_CTRL(b)    REG32((b) + 0x00) /* bit 0 enable, bit 3 interrupt enable */
#define TIMER_VALUE(b)   REG32((b) + 0x04)
#define TIMER_RELOAD(b)  REG32((b) + 0x08)
#define TIMER_INTCLR(b)  REG32((b) + 0x0C) /* read: interrupt status; write 1: clear */
#define TIMER_CTRL_EN    (1u << 0)
#define TIMER_CTRL_IRQEN (1u << 3)

/* CMSDK APB dual timer (ARM DDI 0479), first half only: a 32-bit down counter. */
#define DUALTIMER_BASE   0x40002000u
#define DUALTIMER1_LOAD  REG32(DUALTIMER_BASE + 0x00)
#define DUALTIMER1_VALUE REG32(DUALTIMER_BASE + 0x04)
#define DUALTIMER1_CTRL  REG32(DUALTIMER_BASE + 0x08) /* bit 7 enable, bit 6 periodic, bit 5 IRQ, bit 1 32-bit */

/* NVIC (ARMv7-M architecture reference manual, B3.4). */
#define NVIC_ISER(n)  REG32(0xE000E100 + 4 * (n)) /* write 1: enable IRQ */
#define NVIC_ICER(n)  REG32(0xE000E180 + 4 * (n)) /* write 1: disable IRQ */
#define NVIC_ISPR(n)  REG32(0xE000E200 + 4 * (n)) /* write 1: make IRQ pending */
#define NVIC_IPR8(n)  (*(volatile uint8_t *)(0xE000E400 + (n))) /* one priority byte per IRQ */
#define NVIC_STIR     REG32(0xE000EF00)           /* write n: trigger IRQ n from software */

/* System control block: fault status and enables (ARMv7-M B3.2). */
#define SCB_ICSR        REG32(0xE000ED04) /* bit 28 PENDSVSET: make PendSV pending */
#define SCB_SHPR3       REG32(0xE000ED20) /* bits 16-23: PendSV priority, 24-31: SysTick */
#define ICSR_PENDSVSET  (1u << 28)
#define ICSR_PENDSTSET  (1u << 26) /* SysTick is pending */
#define SCB_SHCSR       REG32(0xE000ED24) /* bit 16: MemManage fault enable */
#define SCB_CFSR        REG32(0xE000ED28) /* bits 0-7: MemManage status; bit 7: MMFAR valid */
#define SCB_MMFAR       REG32(0xE000ED34) /* the address a MemManage fault was about */
#define SHCSR_MEMFAULTENA (1u << 16)

/* MPU, PMSAv7 (ARMv7-M B3.5): 8 regions on Cortex-M3. */
#define MPU_TYPE        REG32(0xE000ED90)
#define MPU_CTRL        REG32(0xE000ED94) /* bit 0 enable, bit 2 PRIVDEFENA: default map for privileged code */
#define MPU_RNR         REG32(0xE000ED98) /* which region the next two registers talk about */
#define MPU_RBAR        REG32(0xE000ED9C) /* region base address (aligned to its size) */
#define MPU_RASR        REG32(0xE000EDA0) /* bit 0 enable, bits 1-5 SIZE (2^(SIZE+1) bytes), bits 24-26 AP, bit 28 XN */
#define MPU_CTRL_ENABLE     (1u << 0)
#define MPU_CTRL_PRIVDEFENA (1u << 2)

/* IRQ numbers on AN385, and the names of their handlers (boot.c). */
#define TIMER0_IRQn 8
#define TIMER1_IRQn 9
#define TIMER0_IRQHandler IRQ8_Handler
#define TIMER1_IRQHandler IRQ9_Handler

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_puthex(uint32_t v);  /* 0x%08x */
void uart_putdec(uint32_t v);

/* Ends the QEMU run with an exit code, through Arm semihosting (SYS_EXIT). */
void semihost_exit(int code) __attribute__((noreturn));

#endif /* MPS2_H */
