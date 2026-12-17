/* main.c — Lab 9.2 (given): everything below comes from the devicetree and Kconfig. */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/counter.h>
#include <zephyr/kernel.h>

#include "lab.h"

#define USER_NODE DT_PATH(zephyr_user)

#if DT_NODE_HAS_PROP(USER_NODE, sample_timer) && defined(CONFIG_COUNTER) && defined(CONFIG_APP_SAMPLES)

#define TIMER_NODE DT_PHANDLE(USER_NODE, sample_timer)
#define PERIOD_US  DT_PROP(USER_NODE, sample_period_us)

static const struct device *const timer = DEVICE_DT_GET(TIMER_NODE);
K_SEM_DEFINE(period_sem, 0, CONFIG_APP_SAMPLES);

static void on_top(const struct device *dev, void *user_data) /* interrupt context */
{
	ARG_UNUSED(dev);
	ARG_UNUSED(user_data);
	k_sem_give(&period_sem);
}

static void measure(void)
{
	struct counter_top_cfg top = { .callback = on_top };
	uint32_t first = 0, last = 0;

	printk("sample timer: %s at 0x%08x, IRQ %d\n", DT_NODE_FULL_NAME(TIMER_NODE),
	       (uint32_t)DT_REG_ADDR(TIMER_NODE), DT_IRQN(TIMER_NODE));
	if (!device_is_ready(timer)) {
		printk("  driver not ready\n");
		lab_exit(1);
	}
	top.ticks = counter_us_to_ticks(timer, PERIOD_US);
	printk("  the driver counts at %u Hz: %d us = %u timer ticks\n",
	       counter_get_frequency(timer), PERIOD_US, top.ticks);
	/*
	 * Start first: this driver's start() writes CTRL = enable and so clears the
	 * interrupt enable that set_top_value() sets.
	 */
	counter_start(timer);
	counter_set_top_value(timer, &top);
	for (int i = 0; i < CONFIG_APP_SAMPLES; i++) {
		k_sem_take(&period_sem, K_FOREVER);
		last = k_cycle_get_32(); /* SysTick's 25 MHz cycle count: the stopwatch */
		if (i == 0) {
			first = last;
		}
	}
	counter_stop(timer);
	printk("  %d periods (CONFIG_APP_SAMPLES), measured with SysTick: %u us each\n",
	       CONFIG_APP_SAMPLES,
	       (k_cyc_to_us_near32(last - first) + (CONFIG_APP_SAMPLES - 1) / 2) /
		       (CONFIG_APP_SAMPLES - 1));
}

#else

static void measure(void)
{
	printk("not configured yet:%s%s%s\n",
	       DT_NODE_HAS_PROP(USER_NODE, sample_timer) ? "" : " no sample-timer in /zephyr,user;",
	       IS_ENABLED(CONFIG_COUNTER) ? "" : " CONFIG_COUNTER is off;",
#ifdef CONFIG_APP_SAMPLES
	       ""
#else
	       " no CONFIG_APP_SAMPLES"
#endif
	);
}

#endif

int main(void)
{
	printk("Lab 9.2: devicetree, a driver and our own Kconfig option\n");
	printk("timer1: %s\n",
	       DT_NODE_HAS_STATUS_OKAY(DT_NODELABEL(timer1))
		       ? "enabled"
		       : "disabled in the devicetree: no driver instance was built for it");
	measure();
	lab_exit(0);
}
