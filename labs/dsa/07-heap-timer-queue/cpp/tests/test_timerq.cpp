#include <array>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

#include "check.h"
#include "timerq.hpp"

static constexpr std::size_t cap = 64;
static std::array<Timer *, cap> storage;
static std::array<Timer, cap> tm;
static constexpr std::uint32_t max32 = std::numeric_limits<std::uint32_t>::max();

static TimerQueue setup(std::size_t n = cap)
{
	tm.fill(Timer{});
	return TimerQueue(lab::span(storage).first(n));
}

TEST(pops_in_deadline_order)
{
	TimerQueue q = setup();
	const std::uint32_t exp[] = { 50, 10, 30, 20, 40 };

	for (int i = 0; i < 5; i++)
		CHECK(q.add(tm[i], exp[i]) == AddResult::ok);
	CHECK(q.check());
	CHECK(q.peek() == &tm[1]);
	CHECK(q.pop_expired(5) == nullptr); // nothing due yet
	CHECK_EQ(q.size(), 5);
	for (std::uint32_t want = 10; want <= 50; want += 10) {
		Timer *t = q.pop_expired(100);

		CHECK(t != nullptr);
		if (!t)
			return;
		CHECK_EQ(t->expires, want);
		CHECK(t->idx == Timer::not_queued);
		CHECK(q.check());
	}
	CHECK(q.pop_expired(100) == nullptr);
}

TEST(due_exactly_at_expires)
{
	TimerQueue q = setup();

	CHECK(q.add(tm[0], 1000) == AddResult::ok);
	CHECK(q.pop_expired(999) == nullptr);
	CHECK(q.pop_expired(1000) == &tm[0]);
}

TEST(equal_deadlines_fire_in_add_order)
{
	TimerQueue q = setup();
	std::vector<long> order;

	for (int i = 0; i < 8; i++)
		q.add(tm[i], 7);
	while (Timer *t = q.pop_expired(7)) {
		order.push_back(t - tm.data());
		if (order.size() > 8)
			break;
	}
	CHECK(order == std::vector<long>({ 0, 1, 2, 3, 4, 5, 6, 7 }));
}

TEST(tick_counter_wraps_around)
{
	TimerQueue q = setup();

	// now = max32 - 10: deadlines 3 and 10 are AFTER the wrap, i.e. later.
	q.add(tm[0], 10u);
	q.add(tm[1], max32);
	q.add(tm[2], 3u);
	q.add(tm[3], max32 - 5);
	CHECK(q.peek() == &tm[3]); // a plain `<` would pick 3
	CHECK(q.pop_expired(max32 - 1) == &tm[3]);
	CHECK(q.pop_expired(max32 - 1) == nullptr);
	CHECK(q.pop_expired(20) == &tm[1]);
	CHECK(q.pop_expired(20) == &tm[2]);
	CHECK(q.pop_expired(20) == &tm[0]);
}

TEST(error_cases)
{
	TimerQueue q = setup(3);
	std::array<Timer *, 4> other_storage;
	TimerQueue other(other_storage);

	CHECK(!q.cancel(tm[0])); // never queued
	CHECK(q.add(tm[0], 5) == AddResult::ok);
	CHECK(q.add(tm[0], 6) == AddResult::already_queued);
	// Queued in q at index 0, and `other` also has a timer at index 0: only the
	// heap[idx] == &t check can tell that tm[0] is not in `other`.
	CHECK(other.add(tm[4], 9) == AddResult::ok);
	CHECK(!other.cancel(tm[0]));
	CHECK(other.size() == 1 && other.peek() == &tm[4] && tm[4].idx == 0 && tm[0].idx == 0);
	CHECK(q.add(tm[1], 5) == AddResult::ok);
	CHECK(q.add(tm[2], 5) == AddResult::ok);
	CHECK(q.add(tm[3], 5) == AddResult::full);
	CHECK(tm[3].idx == Timer::not_queued);
	CHECK(q.cancel(tm[1]));
	CHECK(!q.cancel(tm[1]));
	CHECK(q.add(tm[3], 5) == AddResult::ok); // room again
	CHECK_EQ(q.size(), 3);
	CHECK(q.check());
}

// Heap after adding 1,10,2,11,12,3,4:   [1, 10, 2, 11, 12, 3, 4]
// Cancelling 12 (index 4) moves the last timer (4) into index 4, under parent 10:
// it must sift UP, not down.
TEST(cancel_may_need_sift_up)
{
	TimerQueue q = setup();
	const std::uint32_t exp[] = { 1, 10, 2, 11, 12, 3, 4 };
	const std::uint32_t want[] = { 1, 2, 3, 4, 10, 11 };

	for (int i = 0; i < 7; i++)
		q.add(tm[i], exp[i]);
	CHECK_EQ(tm[4].idx, 4);
	CHECK(q.cancel(tm[4]));
	CHECK(q.check());
	CHECK_EQ(tm[6].idx, 1);
	for (std::uint32_t w : want) {
		Timer *t = q.pop_expired(100);

		CHECK(t && t->expires == w);
		if (!t)
			return;
	}
}

// Random add / cancel / pop, compared with a brute-force model.
TEST(matches_reference_model)
{
	TimerQueue q = setup();
	std::uint32_t now = max32 - 30000, seq = 0; // the tick counter wraps mid-test
	std::array<std::uint32_t, cap> mseq{};
	std::array<bool, cap> queued{};
	int mismatches = 0, bad_heap = 0;
	std::mt19937 rng(11);

	for (int op = 0; op < 200000 && mismatches < 5; op++) {
		std::size_t i = rng() % cap;
		unsigned r = rng() % 4;

		if (r <= 1) {
			AddResult e = q.add(tm[i], now + rng() % 2000);

			if (e != (queued[i] ? AddResult::already_queued : AddResult::ok))
				mismatches++;
			if (!queued[i] && e == AddResult::ok) {
				queued[i] = true;
				mseq[i] = seq++;
			}
		} else if (r == 2) {
			if (q.cancel(tm[i]) != queued[i])
				mismatches++;
			queued[i] = false;
		} else {
			long best = -1;

			now += rng() % 40;
			for (std::size_t k = 0; k < cap; k++) {
				if (!queued[k] || tick_before(now, tm[k].expires))
					continue;
				if (best < 0 || tick_before(tm[k].expires, tm[best].expires) ||
				    (tm[k].expires == tm[best].expires && mseq[k] < mseq[best]))
					best = (long)k;
			}
			if (q.pop_expired(now) != (best < 0 ? nullptr : &tm[best]))
				mismatches++;
			if (best >= 0)
				queued[best] = false;
		}
		if (!q.check())
			bad_heap++;
	}
	CHECK_EQ(mismatches, 0);
	CHECK_EQ(bad_heap, 0);
}

// A tick handler drives 20 periodic timers for 100 000 ticks.
TEST(periodic_timers_fire_on_time)
{
	TimerQueue q = setup();
	std::array<std::uint32_t, 20> period, fired{};
	std::uint32_t late = 0;

	for (std::size_t i = 0; i < 20; i++) {
		period[i] = (std::uint32_t)(3 + i * 7);
		q.add(tm[i], period[i]);
	}
	for (std::uint32_t now = 1; now <= 100000; now++) {
		while (Timer *t = q.pop_expired(now)) {
			std::size_t i = (std::size_t)(t - tm.data());

			if (t->expires != now)
				late++;
			fired[i]++;
			q.add(*t, t->expires + period[i]); // re-arm from the deadline: no drift
		}
	}
	CHECK_EQ(late, 0);
	for (std::size_t i = 0; i < 20; i++)
		CHECK_EQ(fired[i], 100000 / period[i]);
}

int main()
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
