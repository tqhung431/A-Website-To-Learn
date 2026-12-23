/*
 * Tests for Lab 2.1, under ThreadSanitizer (make). "Does it block?" is checked by giving a
 * thread 100 ms and looking at a flag it sets after the call returns. The watchdog fails a
 * thread that sleeps forever (for example a close() that wakes only one waiter).
 * Only the main thread calls CHECK.
 */
#include <stdatomic.h>
#include <time.h>

#include "bq.h"
#include "check.h"
#include "watchdog.h"

static void sleep_ms(long ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

TEST(fifo_in_one_thread)
{
	struct bq q;
	int v = 0;

	CHECK_EQ(bq_init(&q, 3), 0);
	CHECK_EQ(bq_push(&q, 1), 0);
	CHECK_EQ(bq_push(&q, 2), 0);
	CHECK_EQ(bq_push(&q, 3), 0);
	CHECK_EQ(bq_size(&q), 3);
	for (int want = 1; want <= 3; want++) {
		CHECK_EQ(bq_pop(&q, &v), 0);
		CHECK_EQ(v, want);
	}
	/* wrap around the end of the buffer */
	for (int round = 0; round < 5; round++) {
		CHECK_EQ(bq_push(&q, 10 * round), 0);
		CHECK_EQ(bq_push(&q, 10 * round + 1), 0);
		CHECK_EQ(bq_pop(&q, &v), 0);
		CHECK_EQ(v, 10 * round);
		CHECK_EQ(bq_pop(&q, &v), 0);
		CHECK_EQ(v, 10 * round + 1);
	}
	CHECK_EQ(bq_size(&q), 0);
	bq_destroy(&q);
}

struct call {
	struct bq *q;
	int value;    /* push: the item; pop: what came out */
	int rc;
	atomic_int done;
};

static void *do_push(void *arg)
{
	struct call *c = arg;
	c->rc = bq_push(c->q, c->value);
	atomic_store(&c->done, 1);
	return NULL;
}

static void *do_pop(void *arg)
{
	struct call *c = arg;
	c->rc = bq_pop(c->q, &c->value);
	atomic_store(&c->done, 1);
	return NULL;
}

TEST(push_waits_while_full)
{
	struct bq q;
	pthread_t t;
	int v;

	bq_init(&q, 2);
	bq_push(&q, 1);
	bq_push(&q, 2);
	struct call c = { .q = &q, .value = 3 };
	pthread_create(&t, NULL, do_push, &c);
	sleep_ms(100);
	CHECK_EQ(atomic_load(&c.done), 0); /* still waiting for a slot */
	CHECK_EQ(bq_pop(&q, &v), 0);
	CHECK_EQ(v, 1);
	pthread_join(t, NULL);
	CHECK_EQ(c.rc, 0);
	CHECK_EQ(bq_size(&q), 2);
	bq_destroy(&q);
}

TEST(pop_waits_while_empty)
{
	struct bq q;
	pthread_t t;

	bq_init(&q, 4);
	struct call c = { .q = &q };
	pthread_create(&t, NULL, do_pop, &c);
	sleep_ms(100);
	CHECK_EQ(atomic_load(&c.done), 0);
	CHECK_EQ(bq_push(&q, 42), 0);
	pthread_join(t, NULL);
	CHECK_EQ(c.rc, 0);
	CHECK_EQ(c.value, 42);
	bq_destroy(&q);
}

/* Three consumers wait on an empty queue and one producer on a full one: close() must
 * wake all four, and they must all fail. */
TEST(close_wakes_every_waiter)
{
	struct bq empty, full;
	pthread_t t[4];
	struct call c[4];

	bq_init(&empty, 4);
	bq_init(&full, 1);
	bq_push(&full, 7);
	for (int i = 0; i < 3; i++) {
		c[i] = (struct call){ .q = &empty };
		pthread_create(&t[i], NULL, do_pop, &c[i]);
	}
	c[3] = (struct call){ .q = &full, .value = 8 };
	pthread_create(&t[3], NULL, do_push, &c[3]);
	sleep_ms(100);
	bq_close(&empty);
	bq_close(&full);
	for (int i = 0; i < 4; i++) {
		pthread_join(t[i], NULL);
		CHECK_EQ(c[i].rc, -1);
	}
	int v = 0;
	CHECK_EQ(bq_pop(&full, &v), 0); /* the item queued before close is still there */
	CHECK_EQ(v, 7);
	CHECK_EQ(bq_pop(&full, &v), -1);
	bq_destroy(&empty);
	bq_destroy(&full);
}

TEST(close_then_drain)
{
	struct bq q;
	int v = 0;

	bq_init(&q, 4);
	bq_push(&q, 1);
	bq_push(&q, 2);
	bq_close(&q);
	CHECK_EQ(bq_push(&q, 3), -1);
	CHECK_EQ(bq_pop(&q, &v), 0);
	CHECK_EQ(v, 1);
	CHECK_EQ(bq_pop(&q, &v), 0);
	CHECK_EQ(v, 2);
	CHECK_EQ(bq_pop(&q, &v), -1);
	CHECK_EQ(bq_pop(&q, &v), -1);
	bq_destroy(&q);
}

#define PRODUCERS 4
#define CONSUMERS 4
#define PER_PRODUCER 20000

struct producer {
	struct bq *q;
	int id;
	int failed;
};

static void *produce(void *arg)
{
	struct producer *p = arg;
	for (int i = 0; i < PER_PRODUCER; i++)
		if (bq_push(p->q, p->id * 1000000 + i) != 0)
			p->failed++;
	return NULL;
}

struct consumer {
	struct bq *q;
	long count;
	long long sum;
	int last[PRODUCERS]; /* last item seen from each producer */
	int out_of_order;
};

static void *consume(void *arg)
{
	struct consumer *c = arg;
	int v;

	for (int p = 0; p < PRODUCERS; p++)
		c->last[p] = -1;
	while (bq_pop(c->q, &v) == 0) {
		int p = v / 1000000, i = v % 1000000;
		if (p < 0 || p >= PRODUCERS || i <= c->last[p])
			c->out_of_order++; /* FIFO: one producer's items come out in order */
		else
			c->last[p] = i;
		c->count++;
		c->sum += v;
	}
	return NULL;
}

TEST(producers_and_consumers_lose_nothing)
{
	struct bq q;
	pthread_t pt[PRODUCERS], ct[CONSUMERS];
	struct producer p[PRODUCERS];
	struct consumer c[CONSUMERS] = { 0 };
	long long want_sum = 0;
	long count = 0;
	long long sum = 0;
	int failed = 0, out_of_order = 0;

	bq_init(&q, 8); /* small: producers and consumers really have to wait for each other */
	for (int i = 0; i < CONSUMERS; i++) {
		c[i].q = &q;
		pthread_create(&ct[i], NULL, consume, &c[i]);
	}
	for (int i = 0; i < PRODUCERS; i++) {
		p[i] = (struct producer){ .q = &q, .id = i };
		pthread_create(&pt[i], NULL, produce, &p[i]);
		for (int k = 0; k < PER_PRODUCER; k++)
			want_sum += i * 1000000LL + k;
	}
	for (int i = 0; i < PRODUCERS; i++) {
		pthread_join(pt[i], NULL);
		failed += p[i].failed;
	}
	bq_close(&q); /* every item is in; consumers stop once the queue is drained */
	for (int i = 0; i < CONSUMERS; i++) {
		pthread_join(ct[i], NULL);
		count += c[i].count;
		sum += c[i].sum;
		out_of_order += c[i].out_of_order;
	}
	CHECK_EQ(failed, 0);
	CHECK_EQ(count, PRODUCERS * PER_PRODUCER);
	CHECK(sum == want_sum);
	CHECK_EQ(out_of_order, 0);
	bq_destroy(&q);
}

int main(void)
{
	watchdog(60);
	RUN(fifo_in_one_thread);
	RUN(push_waits_while_full);
	RUN(pop_waits_while_empty);
	RUN(close_wakes_every_waiter);
	RUN(close_then_drain);
	RUN(producers_and_consumers_lose_nothing);
	return check_summary();
}
