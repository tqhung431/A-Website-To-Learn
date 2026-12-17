/* main.c — Lab 8.2 (given): one second of a mostly idle system, with and without ticks. */
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "mps2.h"
#include "tickless.h"

#define PERIOD   100  /* the sensor task, in ticks (ms) */
#define SAMPLES  10   /* one second */
#define IRQ_PRIO 6    /* below configMAX_SYSCALL_INTERRUPT_PRIORITY (5): may use FromISR calls */

/* Button presses, in microseconds after the start: halfway between two ticks. */
static const uint32_t press_us[] = { 137500, 642500 };
#define PRESSES 2

static volatile uint32_t systick_irqs;
static TickType_t t0;
static uint32_t wall0;
static TickType_t sensor_tick[SAMPLES], button_tick[PRESSES];
static uint32_t sensor_wall[SAMPLES], button_wall[PRESSES];
static SemaphoreHandle_t press;
static TaskHandle_t main_handle;
static int presses;

void port_systick_handler(void); /* the port's xPortSysTickHandler, renamed (lab_config.h) */

void SysTick_Handler(void)
{
	systick_irqs++;
	port_systick_handler();
}

/* The dual timer runs free at 25 MHz, from 0xffffffff down: a clock SysTick does not touch. */
static uint32_t wall_us(void)
{
	return (0xffffffffu - DUALTIMER1_VALUE) / (configCPU_CLOCK_HZ / 1000000);
}

static uint32_t since_start_ms(uint32_t wall)
{
	return (wall - wall0) / 1000;
}

void TIMER0_IRQHandler(void) /* the "button" */
{
	BaseType_t woken = pdFALSE;

	TIMER_INTCLR(TIMER0_BASE) = 1;
	if (++presses < PRESSES)
		TIMER_RELOAD(TIMER0_BASE) = (press_us[presses] - press_us[presses - 1]) * 25 - 1;
	else
		TIMER_CTRL(TIMER0_BASE) = 0;
	xSemaphoreGiveFromISR(press, &woken);
	portYIELD_FROM_ISR(woken);
}

/*
 * Poll the NVIC instead of WFI (see the lab page). Under -icount every device register read is
 * slow for QEMU, so spin on plain instructions between reads: virtual time then runs fast, and
 * the wake-up is noticed within a few microseconds, which the tick accounting does not depend on.
 */
void cpu_sleep(void)
{
	while (!(NVIC_ISPR(0) & NVIC_ISER(0)))
		for (int i = 0; i < 256; i++)
			__asm__ volatile("");
}

void TIMER1_IRQHandler(void) /* the tickless wake-up timer: nothing to do but clear it */
{
	TIMER_INTCLR(TIMER1_BASE) = 1;
}

static void sensor_task(void *arg)
{
	TickType_t next = t0;

	(void)arg;
	for (int i = 0; i < SAMPLES; i++) {
		xTaskDelayUntil(&next, PERIOD);
		sensor_tick[i] = xTaskGetTickCount() - t0;
		sensor_wall[i] = since_start_ms(wall_us());
	}
	xTaskNotifyGive(main_handle);
	vTaskSuspend(NULL);
}

static void button_task(void *arg)
{
	(void)arg;
	for (int i = 0; i < PRESSES; i++) {
		xSemaphoreTake(press, portMAX_DELAY);
		button_tick[i] = xTaskGetTickCount() - t0;
		button_wall[i] = since_start_ms(wall_us());
	}
	vTaskSuspend(NULL);
}

static void list(const char *what, const TickType_t *ticks, const uint32_t *wall, int n)
{
	uart_puts(what);
	uart_puts(" at tick:");
	for (int i = 0; i < n; i++) {
		uart_puts(" ");
		uart_putdec(ticks[i]);
	}
	uart_puts("\n    real time, ms:");
	for (int i = 0; i < n; i++) {
		uart_puts(" ");
		uart_putdec(wall[i]);
	}
	uart_puts("\n");
}

static void main_task(void *arg)
{
	uint32_t irqs0;

	(void)arg;
	vTaskDelay(1); /* start right after a tick */
	t0 = xTaskGetTickCount();
	wall0 = wall_us();
	irqs0 = systick_irqs;
	TIMER_RELOAD(TIMER0_BASE) = press_us[0] * 25 - 1;
	TIMER_VALUE(TIMER0_BASE) = press_us[0] * 25 - 1;
	TIMER_CTRL(TIMER0_BASE) = TIMER_CTRL_EN | TIMER_CTRL_IRQEN;
	xTaskCreate(sensor_task, "sensor", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
	xTaskCreate(button_task, "button", configMINIMAL_STACK_SIZE, NULL, 3, NULL);

	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
	list("  sensor", sensor_tick, sensor_wall, SAMPLES);
	list("  button", button_tick, button_wall, PRESSES);
	uart_puts("  SysTick interrupts in that second: ");
	uart_putdec(systick_irqs - irqs0);
	uart_puts("\n  sleeps: ");
	uart_putdec(tickless_stats.sleeps);
	uart_puts(", ended by TIMER1 ");
	uart_putdec(tickless_stats.by_timer);
	uart_puts(", by another interrupt ");
	uart_putdec(tickless_stats.sleeps - tickless_stats.by_timer);
	uart_puts("; ticks slept through: ");
	uart_putdec(tickless_stats.ticks_slept);
	uart_puts("\n");
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 8.2: tickless idle\n");
	uart_puts("1 s: a sensor task every 100 ms, button presses at 137.5 and 642.5 ms\n");
	DUALTIMER1_LOAD = 0xffffffffu;
	DUALTIMER1_CTRL = 0x82; /* enabled, free-running, 32-bit, no interrupt */
	press = xSemaphoreCreateBinary();
	NVIC_IPR8(TIMER0_IRQn) = IRQ_PRIO << (8 - configPRIO_BITS);
	NVIC_IPR8(TIMER1_IRQn) = IRQ_PRIO << (8 - configPRIO_BITS);
	NVIC_ISER(0) = 1u << TIMER0_IRQn | 1u << TIMER1_IRQn;
	xTaskCreate(main_task, "main", configMINIMAL_STACK_SIZE * 2, NULL, 4, &main_handle);
	vTaskStartScheduler();
	return 1;
}
