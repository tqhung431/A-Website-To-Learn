/*
 * Tests for Lab 7.1, under ThreadSanitizer (make). Only the main thread calls CHECK.
 * The speed itself is not tested (it depends on the machine): run make bench for that.
 */
#include <pthread.h>
#include <stdalign.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdlib.h>

#include "check.h"
#include "counter.h"
#include "watchdog.h"

TEST(each_shard_has_its_own_cache_line)
{
	CHECK_EQ(alignof(struct shard), CACHE_LINE);
	CHECK_EQ(sizeof(struct shard), CACHE_LINE);
	CHECK_EQ(offsetof(struct counter, shard[1]), CACHE_LINE);
}

TEST(one_thread)
{
	static struct counter c;

	counter_init(&c);
	CHECK_EQ(counter_read(&c), 0);
	counter_add(&c, 0, 5);
	counter_add(&c, 3, 7);
	counter_add(&c, 11, 1); /* 11 % 8 == 3 */
	CHECK_EQ(counter_read(&c), 13);
	CHECK_EQ(atomic_load(&c.shard[3].value), 8); /* the hint picks the shard */
}

#define ADDERS 8
#define ADDS 100000

struct adder {
	struct counter *c;
	unsigned hint;
};

static void *add_many(void *arg)
{
	struct adder *a = arg;
	for (int i = 0; i < ADDS; i++)
		counter_add(a->c, a->hint, 1);
	return NULL;
}

TEST(no_add_is_lost)
{
	static struct counter c;
	pthread_t t[ADDERS];
	struct adder a[ADDERS];

	counter_init(&c);
	for (unsigned i = 0; i < ADDERS; i++) {
		a[i] = (struct adder){ &c, i % 3 }; /* several threads share shards 0..2 */
		pthread_create(&t[i], NULL, add_many, &a[i]);
	}
	for (int i = 0; i < ADDERS; i++)
		pthread_join(t[i], NULL);
	CHECK_EQ(counter_read(&c), (uint64_t)ADDERS * ADDS);
}

/* A reader running next to the adders: the values it sees never go down and never pass
 * the final total. */
static atomic_int adders_done;

static void *watch(void *arg)
{
	struct counter *c = arg;
	uint64_t last = 0, *bad = calloc(1, sizeof *bad);
	while (!atomic_load(&adders_done)) {
		uint64_t v = counter_read(c);
		if (v < last || v > (uint64_t)ADDERS * ADDS)
			(*bad)++;
		last = v;
	}
	return bad;
}

TEST(reads_while_adding_only_go_up)
{
	static struct counter c;
	pthread_t t[ADDERS], r;
	struct adder a[ADDERS];
	void *bad;

	counter_init(&c);
	atomic_store(&adders_done, 0);
	pthread_create(&r, NULL, watch, &c);
	for (unsigned i = 0; i < ADDERS; i++) {
		a[i] = (struct adder){ &c, i };
		pthread_create(&t[i], NULL, add_many, &a[i]);
	}
	for (int i = 0; i < ADDERS; i++)
		pthread_join(t[i], NULL);
	atomic_store(&adders_done, 1);
	pthread_join(r, &bad);
	CHECK_EQ(*(uint64_t *)bad, 0);
	free(bad);
	CHECK_EQ(counter_read(&c), (uint64_t)ADDERS * ADDS);
}

int main(void)
{
	watchdog(60);
	RUN(each_shard_has_its_own_cache_line);
	RUN(one_thread);
	RUN(no_add_is_lost);
	RUN(reads_while_adding_only_go_up);
	return check_summary();
}
