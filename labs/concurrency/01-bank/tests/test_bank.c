/*
 * Tests for Lab 1.1. Run under ThreadSanitizer (make): a data race fails, and so does
 * locking two mutexes in inconsistent orders ("lock-order-inversion"), even on a run that
 * happened not to deadlock. The watchdog turns a real deadlock into a failure.
 * Only the main thread calls CHECK: worker threads return what they saw.
 */
#include <stdint.h>
#include <stdlib.h>

#include "bank.h"
#include "check.h"
#include "watchdog.h"

#define ACCOUNTS 8
#define START 1000

static uint64_t xorshift(uint64_t *s)
{
	*s ^= *s << 13;
	*s ^= *s >> 7;
	*s ^= *s << 17;
	return *s;
}

TEST(rules_in_one_thread)
{
	struct bank b;

	CHECK_EQ(bank_init(&b, 4, 100), 0);
	CHECK_EQ(bank_transfer(&b, 1, 1, 10), BANK_EINVAL);
	CHECK_EQ(bank_transfer(&b, 0, 4, 10), BANK_EINVAL);
	CHECK_EQ(bank_transfer(&b, 9, 0, 10), BANK_EINVAL);
	CHECK_EQ(bank_transfer(&b, 0, 1, 0), BANK_EINVAL);
	CHECK_EQ(bank_transfer(&b, 0, 1, -5), BANK_EINVAL);
	CHECK_EQ(bank_transfer(&b, 0, 1, 101), BANK_EFUNDS);
	CHECK_EQ(bank_balance(&b, 0), 100); /* a refused transfer changes nothing */
	CHECK_EQ(bank_transfer(&b, 0, 1, 30), BANK_OK);
	CHECK_EQ(bank_transfer(&b, 3, 2, 100), BANK_OK); /* the whole balance */
	CHECK_EQ(bank_balance(&b, 0), 70);
	CHECK_EQ(bank_balance(&b, 1), 130);
	CHECK_EQ(bank_balance(&b, 2), 200);
	CHECK_EQ(bank_balance(&b, 3), 0);
	CHECK_EQ(bank_total(&b), 400);
	bank_destroy(&b);
}

struct worker {
	struct bank *b;
	uint64_t seed;
	int ops;
	long done; /* transfers that went through */
};

static void *random_transfers(void *arg)
{
	struct worker *w = arg;

	for (int i = 0; i < w->ops; i++) {
		size_t from = xorshift(&w->seed) % w->b->n;
		size_t to = xorshift(&w->seed) % w->b->n;
		int64_t amount = 1 + (int64_t)(xorshift(&w->seed) % 50);
		if (bank_transfer(w->b, from, to, amount) == BANK_OK)
			w->done++;
	}
	return NULL;
}

TEST(concurrent_transfers_keep_the_money)
{
	struct bank b;
	pthread_t t[8];
	struct worker w[8];
	long done = 0;

	bank_init(&b, ACCOUNTS, START);
	for (int i = 0; i < 8; i++) {
		w[i] = (struct worker){ .b = &b, .seed = 1000 + i, .ops = 40000 };
		pthread_create(&t[i], NULL, random_transfers, &w[i]);
	}
	for (int i = 0; i < 8; i++) {
		pthread_join(t[i], NULL);
		done += w[i].done;
	}
	CHECK(done > 100000); /* most transfers should go through */
	CHECK_EQ(bank_total(&b), ACCOUNTS * START);
	for (size_t i = 0; i < ACCOUNTS; i++)
		CHECK(bank_balance(&b, i) >= 0);
	bank_destroy(&b);
}

struct pair {
	struct bank *b;
	size_t from, to;
};

static void *ping(void *arg)
{
	struct pair *p = arg;

	for (int i = 0; i < 100000; i++)
		bank_transfer(p->b, p->from, p->to, 1);
	return NULL;
}

/* 0 -> 1 and 1 -> 0 at the same time: "lock from, then to" deadlocks here. */
TEST(opposite_directions_do_not_deadlock)
{
	struct bank b;
	pthread_t t1, t2;

	bank_init(&b, 2, START);
	struct pair a = { &b, 0, 1 }, c = { &b, 1, 0 };
	pthread_create(&t1, NULL, ping, &a);
	pthread_create(&t2, NULL, ping, &c);
	pthread_join(t1, NULL);
	pthread_join(t2, NULL);
	CHECK_EQ(bank_total(&b), 2 * START);
	bank_destroy(&b);
}

struct audit {
	struct bank *b;
	int rounds;
	int bad; /* snapshots whose total was wrong */
};

static void *auditor(void *arg)
{
	struct audit *a = arg;

	for (int i = 0; i < a->rounds; i++)
		if (bank_total(a->b) != ACCOUNTS * START)
			a->bad++;
	return NULL;
}

/* While money moves, every total must still be exact: a snapshot, not a moving sum. */
TEST(audit_during_transfers_sees_exact_total)
{
	struct bank b;
	pthread_t t[4], at;
	struct worker w[4];
	struct audit a = { &b, 3000, 0 };

	bank_init(&b, ACCOUNTS, START);
	for (int i = 0; i < 4; i++) {
		w[i] = (struct worker){ .b = &b, .seed = 77 + i, .ops = 30000 };
		pthread_create(&t[i], NULL, random_transfers, &w[i]);
	}
	pthread_create(&at, NULL, auditor, &a);
	for (int i = 0; i < 4; i++)
		pthread_join(t[i], NULL);
	pthread_join(at, NULL);
	CHECK_EQ(a.bad, 0);
	CHECK_EQ(bank_total(&b), ACCOUNTS * START);
	bank_destroy(&b);
}

int main(void)
{
	watchdog(60);
	RUN(rules_in_one_thread);
	RUN(concurrent_transfers_keep_the_money);
	RUN(opposite_directions_do_not_deadlock);
	RUN(audit_during_transfers_sees_exact_total);
	return check_summary();
}
