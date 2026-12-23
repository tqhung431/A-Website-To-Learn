// Tests for Lab 2.1 (C++), under ThreadSanitizer. Only the main thread calls CHECK.
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <vector>

#include "bq.hpp"
#include "check.h"
#include "watchdog.h"

using namespace std::chrono_literals;

TEST(fifo_in_one_thread)
{
	BlockingQueue<int> q(3);
	CHECK(q.push(1));
	CHECK(q.push(2));
	CHECK(q.push(3));
	CHECK_EQ(q.size(), 3);
	for (int want = 1; want <= 3; want++)
		CHECK(q.pop() == want);
	CHECK_THROWS(BlockingQueue<int>(0), std::invalid_argument);
}

TEST(works_with_move_only_items)
{
	BlockingQueue<std::unique_ptr<int>> q(2);
	CHECK(q.push(std::make_unique<int>(5)));
	auto p = q.pop();
	CHECK(p && *p && **p == 5);
}

TEST(push_waits_while_full)
{
	BlockingQueue<int> q(2);
	q.push(1);
	q.push(2);
	std::atomic<bool> done{ false };
	bool ok = false;
	std::thread t([&] { ok = q.push(3); done = true; });
	std::this_thread::sleep_for(100ms);
	CHECK(!done);
	CHECK(q.pop() == 1);
	t.join();
	CHECK(ok);
	CHECK_EQ(q.size(), 2);
}

TEST(pop_waits_while_empty)
{
	BlockingQueue<int> q(4);
	std::atomic<bool> done{ false };
	std::optional<int> got;
	std::thread t([&] { got = q.pop(); done = true; });
	std::this_thread::sleep_for(100ms);
	CHECK(!done);
	CHECK(q.push(42));
	t.join();
	CHECK(got == 42);
}

TEST(close_wakes_every_waiter)
{
	BlockingQueue<int> empty(4), full(1);
	full.push(7);
	std::vector<std::optional<int>> popped(3, 0);
	bool pushed = true;
	std::vector<std::thread> t;
	for (int i = 0; i < 3; i++)
		t.emplace_back([&, i] { popped[i] = empty.pop(); });
	t.emplace_back([&] { pushed = full.push(8); });
	std::this_thread::sleep_for(100ms);
	empty.close();
	full.close();
	for (auto &th : t)
		th.join();
	for (const auto &p : popped)
		CHECK(!p.has_value());
	CHECK(!pushed);
	CHECK(full.pop() == 7);
	CHECK(!full.pop().has_value());
}

TEST(close_then_drain)
{
	BlockingQueue<int> q(4);
	q.push(1);
	q.push(2);
	q.close();
	CHECK(!q.push(3));
	CHECK(q.pop() == 1);
	CHECK(q.pop() == 2);
	CHECK(!q.pop().has_value());
}

TEST(producers_and_consumers_lose_nothing)
{
	constexpr int kProducers = 4, kConsumers = 4, kPer = 20000;
	BlockingQueue<int> q(8);
	struct Seen {
		long count = 0;
		long long sum = 0;
		int out_of_order = 0;
	};
	std::vector<Seen> seen(kConsumers);
	std::vector<std::thread> consumers, producers;
	std::atomic<int> failed{ 0 };

	for (int c = 0; c < kConsumers; c++)
		consumers.emplace_back([&q, &s = seen[c]] {
			std::vector<int> last(kProducers, -1);
			while (auto v = q.pop()) {
				int p = *v / 1000000, i = *v % 1000000;
				if (p < 0 || p >= kProducers || i <= last[p])
					s.out_of_order++;
				else
					last[p] = i;
				s.count++;
				s.sum += *v;
			}
		});
	long long want_sum = 0;
	for (int p = 0; p < kProducers; p++) {
		producers.emplace_back([&q, &failed, p] {
			for (int i = 0; i < kPer; i++)
				if (!q.push(p * 1000000 + i))
					failed++;
		});
		for (int i = 0; i < kPer; i++)
			want_sum += p * 1000000LL + i;
	}
	for (auto &t : producers)
		t.join();
	q.close();
	for (auto &t : consumers)
		t.join();
	long count = 0;
	long long sum = 0;
	int out_of_order = 0;
	for (const auto &s : seen) {
		count += s.count;
		sum += s.sum;
		out_of_order += s.out_of_order;
	}
	CHECK_EQ(failed.load(), 0);
	CHECK_EQ(count, kProducers * kPer);
	CHECK(sum == want_sum);
	CHECK_EQ(out_of_order, 0);
}

int main()
{
	watchdog(60);
	RUN(fifo_in_one_thread);
	RUN(works_with_move_only_items);
	RUN(push_waits_while_full);
	RUN(pop_waits_while_empty);
	RUN(close_wakes_every_waiter);
	RUN(close_then_drain);
	RUN(producers_and_consumers_lose_nothing);
	return check_summary();
}
