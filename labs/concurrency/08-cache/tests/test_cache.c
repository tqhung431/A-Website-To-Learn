/*
 * Tests for Lab 8.1, under ThreadSanitizer (make). Only the main thread calls CHECK.
 */
#include <stdatomic.h>
#include <stdlib.h>
#include <time.h>

#include "cache.h"
#include "check.h"
#include "watchdog.h"

static void sleep_ms(long ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

#define MAX_KEYS 256

/* A loader that counts its calls per key and returns key * 10. */
struct db {
	atomic_int calls[MAX_KEYS];
	long delay_ms;
	pthread_barrier_t *meet; /* if set: every load waits here first */
	atomic_int fail_first;   /* if 1: the first call fails */
};

static int db_load(void *ctx, uint64_t key, long *value)
{
	struct db *db = ctx;
	atomic_fetch_add(&db->calls[key], 1);
	if (db->meet)
		pthread_barrier_wait(db->meet);
	if (db->delay_ms)
		sleep_ms(db->delay_ms);
	if (atomic_exchange(&db->fail_first, 0))
		return -1;
	*value = (long)key * 10;
	return 0;
}

static int total_calls(struct db *db)
{
	int n = 0;
	for (int i = 0; i < MAX_KEYS; i++)
		n += atomic_load(&db->calls[i]);
	return n;
}

TEST(second_get_is_served_from_the_cache)
{
	static struct db db;
	struct cache c;
	long v = 0;

	cache_init(&c, db_load, &db);
	CHECK_EQ(cache_get(&c, 7, &v), 0);
	CHECK_EQ(v, 70);
	v = 0;
	CHECK_EQ(cache_get(&c, 7, &v), 0);
	CHECK_EQ(v, 70);
	CHECK_EQ(cache_get(&c, 8, &v), 0);
	CHECK_EQ(v, 80);
	CHECK_EQ(atomic_load(&db.calls[7]), 1);
	CHECK_EQ(total_calls(&db), 2);
	cache_destroy(&c);
}

/* --- many threads, one call -------------------------------------------------------- */
struct getter {
	struct cache *c;
	uint64_t key;
	pthread_barrier_t *start;
	int rc;
	long v;
};

static void *get_one(void *arg)
{
	struct getter *g = arg;
	if (g->start)
		pthread_barrier_wait(g->start);
	g->rc = cache_get(g->c, g->key, &g->v);
	return NULL;
}

TEST(sixteen_threads_one_load)
{
	static struct db db = { .delay_ms = 50 };
	struct cache c;
	pthread_t t[16];
	struct getter g[16];
	pthread_barrier_t start;
	int ok = 0;

	cache_init(&c, db_load, &db);
	pthread_barrier_init(&start, NULL, 16);
	for (int i = 0; i < 16; i++) {
		g[i] = (struct getter){ &c, 42, &start, -2, 0 };
		pthread_create(&t[i], NULL, get_one, &g[i]);
	}
	for (int i = 0; i < 16; i++) {
		pthread_join(t[i], NULL);
		ok += g[i].rc == 0 && g[i].v == 420;
	}
	CHECK_EQ(ok, 16);
	CHECK_EQ(atomic_load(&db.calls[42]), 1); /* single flight */
	pthread_barrier_destroy(&start);
	cache_destroy(&c);
}

/* --- the loader runs outside the lock --------------------------------------------------
 * Four keys of the SAME shard (0, 8, 16, 24). Each load waits at a barrier of 4: the four
 * loads must run at the same time. Loading under the shard's mutex deadlocks (watchdog). */
TEST(loads_of_one_shard_run_in_parallel)
{
	static struct db db;
	struct cache c;
	pthread_t t[4];
	struct getter g[4];
	pthread_barrier_t meet;
	int ok = 0;

	pthread_barrier_init(&meet, NULL, 4);
	db.meet = &meet;
	cache_init(&c, db_load, &db);
	for (int i = 0; i < 4; i++) {
		g[i] = (struct getter){ &c, (uint64_t)i * CACHE_SHARDS, NULL, -2, 0 };
		pthread_create(&t[i], NULL, get_one, &g[i]);
	}
	for (int i = 0; i < 4; i++) {
		pthread_join(t[i], NULL);
		ok += g[i].rc == 0 && g[i].v == (long)g[i].key * 10;
	}
	CHECK_EQ(ok, 4);
	CHECK_EQ(total_calls(&db), 4);
	db.meet = NULL;
	pthread_barrier_destroy(&meet);
	cache_destroy(&c);
}

/* --- a failure is not cached -------------------------------------------------------- */
TEST(a_failed_load_is_retried)
{
	static struct db db = { .delay_ms = 50 };
	struct cache c;
	pthread_t t[6];
	struct getter g[6];
	pthread_barrier_t start;
	int failed = 0, ok = 0;
	long v = 0;

	atomic_store(&db.fail_first, 1);
	cache_init(&c, db_load, &db);
	pthread_barrier_init(&start, NULL, 6);
	for (int i = 0; i < 6; i++) {
		g[i] = (struct getter){ &c, 5, &start, -2, 0 };
		pthread_create(&t[i], NULL, get_one, &g[i]);
	}
	for (int i = 0; i < 6; i++) {
		pthread_join(t[i], NULL);
		failed += g[i].rc == -1;
		ok += g[i].rc == 0 && g[i].v == 50;
	}
	CHECK_EQ(failed, 1);                    /* only the caller whose load failed */
	CHECK_EQ(ok, 5);                        /* the waiters retried */
	CHECK_EQ(atomic_load(&db.calls[5]), 2); /* one failed load, one good one, no more */
	CHECK_EQ(cache_get(&c, 5, &v), 0);
	CHECK_EQ(v, 50);
	CHECK_EQ(atomic_load(&db.calls[5]), 2);
	pthread_barrier_destroy(&start);
	cache_destroy(&c);
}

/* --- stress: 8 threads, 200 keys, every key loaded exactly once ----------------------- */
struct stresser {
	struct cache *c;
	unsigned seed;
	long wrong;
};

static void *stress(void *arg)
{
	struct stresser *s = arg;
	for (int i = 0; i < 20000; i++) {
		s->seed = s->seed * 1103515245u + 12345u;
		uint64_t key = (s->seed >> 16) % 200;
		long v = -1;
		if (cache_get(s->c, key, &v) != 0 || v != (long)key * 10)
			s->wrong++;
	}
	return NULL;
}

TEST(stress_every_key_loaded_once)
{
	static struct db db;
	struct cache c;
	pthread_t t[8];
	struct stresser s[8];
	long wrong = 0;
	int not_once = 0;

	cache_init(&c, db_load, &db);
	for (int i = 0; i < 8; i++) {
		s[i] = (struct stresser){ &c, 1u + (unsigned)i * 7919u, 0 };
		pthread_create(&t[i], NULL, stress, &s[i]);
	}
	for (int i = 0; i < 8; i++) {
		pthread_join(t[i], NULL);
		wrong += s[i].wrong;
	}
	for (int k = 0; k < 200; k++)
		not_once += atomic_load(&db.calls[k]) != 1;
	CHECK_EQ(wrong, 0);
	CHECK_EQ(not_once, 0);
	cache_destroy(&c);
}

int main(void)
{
	watchdog(60);
	RUN(second_get_is_served_from_the_cache);
	RUN(sixteen_threads_one_load);
	RUN(loads_of_one_shard_run_in_parallel);
	RUN(a_failed_load_is_retried);
	RUN(stress_every_key_loaded_once);
	return check_summary();
}
