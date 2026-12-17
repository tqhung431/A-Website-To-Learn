/* main.c — Lab 9.1: the Lab 2.1 sensor pipeline, in Zephyr. */
#include <zephyr/kernel.h>

#include "lab.h"

#define PERIOD_MS  25 /* the producer: one sample every 25 ms */
#define SAMPLES    16
#define WORK_MS    40 /* the consumer: 40 ms of CPU per sample */
#define DEPTH      4

struct sample {
	uint32_t seq;
	uint32_t t_ms;
};

/* A queue of DEPTH samples, 4-byte aligned, created at build time: no init call. */
K_MSGQ_DEFINE(samples, sizeof(struct sample), DEPTH, 4);

static int send(const struct sample *s)
{
	return k_msgq_put(&samples, s, K_NO_WAIT); /* 0, or -ENOMSG if the queue is full */
}

static void receive(struct sample *s)
{
	k_msgq_get(&samples, s, K_FOREVER);
}

static void wait_next(int64_t *next)
{
	*next += PERIOD_MS;
	k_sleep(K_TIMEOUT_ABS_MS(*next)); /* absolute: time spent working does not add up */
}

/* ---- given from here on ---- */

static uint32_t sent_at[SAMPLES], got[SAMPLES];
static int n_sent, n_dropped, n_got;
static int64_t t0;
K_SEM_DEFINE(done, 0, 1);

static uint32_t now_ms(void)
{
	return (uint32_t)(k_uptime_get() - t0);
}

static void producer(void *a, void *b, void *c)
{
	int64_t next;

	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);
	t0 = next = k_uptime_get();
	for (uint32_t seq = 0; seq < SAMPLES; seq++) {
		struct sample s = { seq, now_ms() };

		k_busy_wait(3000); /* read the sensor: 3 ms */
		sent_at[seq] = s.t_ms;
		if (send(&s) == 0)
			n_sent++;
		else
			n_dropped++;
		wait_next(&next);
	}
	k_sleep(K_MSEC(WORK_MS * (DEPTH + 1))); /* let the consumer drain the queue */
	k_sem_give(&done);
}

static void consumer(void *a, void *b, void *c)
{
	struct sample s;

	ARG_UNUSED(a);
	ARG_UNUSED(b);
	ARG_UNUSED(c);
	for (;;) {
		receive(&s);
		k_busy_wait(WORK_MS * 1000);
		got[n_got++] = s.seq;
	}
}

/* Stack, thread object and start-up, all at build time. Lower number = more urgent. */
K_THREAD_DEFINE(producer_tid, 1024, producer, NULL, NULL, NULL, 5, 0, 10);
K_THREAD_DEFINE(consumer_tid, 1024, consumer, NULL, NULL, NULL, 7, 0, 10);
/* (both start 10 ms after boot: the last argument) */

static void list(const char *what, const uint32_t *v, int n)
{
	printk("  %s", what);
	for (int i = 0; i < n; i++)
		printk(" %u", v[i]);
	printk("\n");
}

int main(void)
{
	printk("Lab 9.1: Zephyr threads, a message queue and Kconfig\n");
	printk("tick: %d Hz; producer priority %d, consumer %d, main %d\n",
	       CONFIG_SYS_CLOCK_TICKS_PER_SEC, k_thread_priority_get(producer_tid),
	       k_thread_priority_get(consumer_tid), k_thread_priority_get(k_current_get()));
	k_sem_take(&done, K_FOREVER);
	list("sample times, ms:", sent_at, SAMPLES);
	printk("  sent %d, dropped %d (queue of %d full)\n", n_sent, n_dropped, DEPTH);
	list("consumer got:", got, n_got);
	lab_exit(0);
}
