#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "check.h"
#include "timerq.h"

#define CAP 64
static struct timer *storage[CAP];
static struct timer tm[CAP];

static void setup(struct timerq *q, size_t cap)
{
	tq_init(q, storage, cap);
	for (int i = 0; i < CAP; i++)
		timer_init(&tm[i], NULL);
}

TEST(pops_in_deadline_order)
{
	struct timerq q;
	const uint32_t exp[] = { 50, 10, 30, 20, 40 };

	setup(&q, CAP);
	for (int i = 0; i < 5; i++)
		CHECK_EQ(tq_add(&q, &tm[i], exp[i]), 0);
	CHECK(tq_check(&q));
	CHECK(tq_peek(&q) == &tm[1]);
	CHECK(tq_pop_expired(&q, 5) == NULL); /* nothing due yet */
	CHECK_EQ(q.n, 5);
	for (uint32_t want = 10; want <= 50; want += 10) {
		struct timer *t = tq_pop_expired(&q, 100);

		CHECK(t != NULL);
		if (!t)
			return;
		CHECK_EQ(t->expires, want);
		CHECK_EQ(t->idx, -1);
		CHECK(tq_check(&q));
	}
	CHECK(tq_pop_expired(&q, 100) == NULL);
}

TEST(due_exactly_at_expires)
{
	struct timerq q;

	setup(&q, CAP);
	CHECK_EQ(tq_add(&q, &tm[0], 1000), 0);
	CHECK(tq_pop_expired(&q, 999) == NULL);
	CHECK(tq_pop_expired(&q, 1000) == &tm[0]);
}

TEST(equal_deadlines_fire_in_add_order)
{
	struct timerq q;
	int order[8], n = 0;
	struct timer *t;

	setup(&q, CAP);
	for (int i = 0; i < 8; i++)
		tq_add(&q, &tm[i], 7);
	while ((t = tq_pop_expired(&q, 7)) && n < 8)
		order[n++] = (int)(t - tm);
	CHECK_EQ(n, 8);
	for (int i = 0; i < n; i++)
		CHECK_EQ(order[i], i);
}

TEST(tick_counter_wraps_around)
{
	struct timerq q;
	struct timer *t;

	setup(&q, CAP);
	/* now = UINT32_MAX - 10: deadlines 3 and 10 are AFTER the wrap, i.e. later. */
	tq_add(&q, &tm[0], 10u);
	tq_add(&q, &tm[1], UINT32_MAX);
	tq_add(&q, &tm[2], 3u);
	tq_add(&q, &tm[3], UINT32_MAX - 5);
	CHECK(tq_peek(&q) == &tm[3]); /* a plain `<` would pick 3 */
	CHECK(tq_pop_expired(&q, UINT32_MAX - 1) == &tm[3]);
	CHECK(tq_pop_expired(&q, UINT32_MAX - 1) == NULL);
	t = tq_pop_expired(&q, 20);
	CHECK(t == &tm[1]);
	CHECK(tq_pop_expired(&q, 20) == &tm[2]);
	CHECK(tq_pop_expired(&q, 20) == &tm[0]);
}

TEST(error_cases)
{
	struct timerq q, other;
	struct timer *other_storage[4];

	setup(&q, 3);
	tq_init(&other, other_storage, 4);
	CHECK_EQ(tq_cancel(&q, &tm[0]), -ENOENT); /* never queued */
	CHECK_EQ(tq_add(&q, &tm[0], 5), 0);
	CHECK_EQ(tq_add(&q, &tm[0], 6), -EBUSY);
	/* Queued in q at index 0, and `other` also has a timer at index 0: only the
	 * heap[idx] == t check can tell that tm[0] is not in `other`. */
	CHECK_EQ(tq_add(&other, &tm[4], 9), 0);
	CHECK_EQ(tq_cancel(&other, &tm[0]), -ENOENT);
	CHECK(other.n == 1 && other.heap[0] == &tm[4] && tm[4].idx == 0 && tm[0].idx == 0);
	CHECK_EQ(tq_add(&q, &tm[1], 5), 0);
	CHECK_EQ(tq_add(&q, &tm[2], 5), 0);
	CHECK_EQ(tq_add(&q, &tm[3], 5), -ENOSPC);
	CHECK_EQ(tm[3].idx, -1);
	CHECK_EQ(tq_cancel(&q, &tm[1]), 0);
	CHECK_EQ(tq_cancel(&q, &tm[1]), -ENOENT);
	CHECK_EQ(tq_add(&q, &tm[3], 5), 0); /* room again */
	CHECK_EQ(q.n, 3);
	CHECK(tq_check(&q));
}

/*
 * Heap after adding 1,10,2,11,12,3,4:   [1, 10, 2, 11, 12, 3, 4]
 * Cancelling 12 (index 4) moves the last timer (4) into index 4, under parent 10:
 * it must sift UP, not down.
 */
TEST(cancel_may_need_sift_up)
{
	struct timerq q;
	const uint32_t exp[] = { 1, 10, 2, 11, 12, 3, 4 };
	const uint32_t want[] = { 1, 2, 3, 4, 10, 11 };

	setup(&q, CAP);
	for (int i = 0; i < 7; i++)
		tq_add(&q, &tm[i], exp[i]);
	CHECK_EQ(tm[4].idx, 4);
	CHECK_EQ(tq_cancel(&q, &tm[4]), 0);
	CHECK(tq_check(&q));
	CHECK_EQ(tm[6].idx, 1);
	for (int i = 0; i < 6; i++) {
		struct timer *t = tq_pop_expired(&q, 100);

		CHECK(t && t->expires == want[i]);
		if (!t)
			return;
	}
}

/* Random add / cancel / pop, compared with a brute-force model. */
TEST(matches_reference_model)
{
	struct timerq q;
	uint32_t now = UINT32_MAX - 30000, seq = 0; /* the tick counter wraps mid-test */
	uint32_t mseq[CAP];
	int queued[CAP] = { 0 }, mismatches = 0, bad_heap = 0;

	setup(&q, CAP);
	srand(11);
	for (int op = 0; op < 200000 && mismatches < 5; op++) {
		int i = rand() % CAP, r = rand() % 4;

		if (r <= 1) {
			int e = tq_add(&q, &tm[i], now + (uint32_t)(rand() % 2000));

			if (e != (queued[i] ? -EBUSY : 0))
				mismatches++;
			if (!queued[i] && e == 0) {
				queued[i] = 1;
				mseq[i] = seq++;
			}
		} else if (r == 2) {
			if (tq_cancel(&q, &tm[i]) != (queued[i] ? 0 : -ENOENT))
				mismatches++;
			queued[i] = 0;
		} else {
			int best = -1;
			struct timer *t;

			now += (uint32_t)(rand() % 40);
			for (int k = 0; k < CAP; k++) {
				if (!queued[k] || tick_before(now, tm[k].expires))
					continue;
				if (best < 0 || tick_before(tm[k].expires, tm[best].expires) ||
				    (tm[k].expires == tm[best].expires && mseq[k] < mseq[best]))
					best = k;
			}
			t = tq_pop_expired(&q, now);
			if (t != (best < 0 ? NULL : &tm[best]))
				mismatches++;
			if (best >= 0)
				queued[best] = 0;
		}
		if (!tq_check(&q))
			bad_heap++;
	}
	CHECK_EQ(mismatches, 0);
	CHECK_EQ(bad_heap, 0);
}

/* A tick handler drives 20 periodic timers for 100 000 ticks. */
TEST(periodic_timers_fire_on_time)
{
	struct timerq q;
	uint32_t period[20], fired[20] = { 0 }, late = 0;

	setup(&q, CAP);
	for (int i = 0; i < 20; i++) {
		period[i] = (uint32_t)(3 + i * 7);
		tq_add(&q, &tm[i], period[i]);
	}
	for (uint32_t now = 1; now <= 100000; now++) {
		struct timer *t;

		while ((t = tq_pop_expired(&q, now))) {
			int i = (int)(t - tm);

			if (t->expires != now)
				late++;
			fired[i]++;
			tq_add(&q, t, t->expires + period[i]); /* re-arm from the deadline: no drift */
		}
	}
	CHECK_EQ(late, 0);
	for (int i = 0; i < 20; i++)
		CHECK_EQ(fired[i], 100000 / period[i]);
}

int main(void)
{
	RUN(pops_in_deadline_order);
	RUN(due_exactly_at_expires);
	RUN(equal_deadlines_fire_in_add_order);
	RUN(tick_counter_wraps_around);
	RUN(error_cases);
	RUN(cancel_may_need_sift_up);
	RUN(matches_reference_model);
	RUN(periodic_timers_fire_on_time);
	return check_summary();
}
