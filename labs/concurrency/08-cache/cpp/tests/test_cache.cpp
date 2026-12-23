// Tests for Lab 8.1 (C++), under ThreadSanitizer. Only the main thread calls CHECK.
#include <array>
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include <pthread.h>

#include "cache.hpp"
#include "check.h"
#include "watchdog.h"

using namespace std::chrono_literals;

struct Db {
	std::array<std::atomic<int>, 256> calls{};
	std::chrono::milliseconds delay{ 0 };
	pthread_barrier_t *meet = nullptr;
	std::atomic<bool> fail_first{ false };

	Cache::Loader loader()
	{
		return [this](std::uint64_t key) -> std::optional<long> {
			calls[key]++;
			if (meet)
				pthread_barrier_wait(meet);
			std::this_thread::sleep_for(delay);
			if (fail_first.exchange(false))
				return std::nullopt;
			return long(key) * 10;
		};
	}
	int total() const
	{
		int n = 0;
		for (auto &c : calls)
			n += c.load();
		return n;
	}
};

TEST(second_get_is_served_from_the_cache)
{
	Db db;
	Cache c(db.loader());
	CHECK_EQ(c.get(7).value_or(-1), 70);
	CHECK_EQ(c.get(7).value_or(-1), 70);
	CHECK_EQ(c.get(8).value_or(-1), 80);
	CHECK_EQ(db.calls[7].load(), 1);
	CHECK_EQ(db.total(), 2);
	CHECK_EQ(c.size(), 2u);
}

TEST(sixteen_threads_one_load)
{
	Db db;
	db.delay = 50ms;
	Cache c(db.loader());
	pthread_barrier_t start;
	pthread_barrier_init(&start, nullptr, 16);
	std::atomic<int> ok{ 0 };
	std::vector<std::thread> t;
	for (int i = 0; i < 16; i++)
		t.emplace_back([&] {
			pthread_barrier_wait(&start);
			ok += c.get(42) == 420L;
		});
	for (auto &th : t)
		th.join();
	CHECK_EQ(ok.load(), 16);
	CHECK_EQ(db.calls[42].load(), 1);
	pthread_barrier_destroy(&start);
}

// Four keys of the SAME shard; each load waits for the other three. Loading under the
// shard's mutex deadlocks, and the watchdog fails the run.
TEST(loads_of_one_shard_run_in_parallel)
{
	Db db;
	pthread_barrier_t meet;
	pthread_barrier_init(&meet, nullptr, 4);
	db.meet = &meet;
	Cache c(db.loader());
	std::atomic<int> ok{ 0 };
	std::vector<std::thread> t;
	for (std::uint64_t i = 0; i < 4; i++)
		t.emplace_back([&, i] { ok += c.get(i * Cache::kShards) == long(i * Cache::kShards * 10); });
	for (auto &th : t)
		th.join();
	CHECK_EQ(ok.load(), 4);
	CHECK_EQ(db.total(), 4);
	pthread_barrier_destroy(&meet);
}

TEST(a_failed_load_is_retried)
{
	Db db;
	db.delay = 50ms;
	db.fail_first = true;
	Cache c(db.loader());
	pthread_barrier_t start;
	pthread_barrier_init(&start, nullptr, 6);
	std::atomic<int> failed{ 0 }, ok{ 0 };
	std::vector<std::thread> t;
	for (int i = 0; i < 6; i++)
		t.emplace_back([&] {
			pthread_barrier_wait(&start);
			auto v = c.get(5);
			failed += !v;
			ok += v == 50L;
		});
	for (auto &th : t)
		th.join();
	CHECK_EQ(failed.load(), 1);
	CHECK_EQ(ok.load(), 5);
	CHECK_EQ(db.calls[5].load(), 2);
	CHECK_EQ(c.get(5).value_or(-1), 50);
	CHECK_EQ(db.calls[5].load(), 2);
	pthread_barrier_destroy(&start);
}

TEST(stress_every_key_loaded_once)
{
	Db db;
	Cache c(db.loader());
	std::atomic<long> wrong{ 0 };
	std::vector<std::thread> t;
	for (unsigned i = 0; i < 8; i++)
		t.emplace_back([&, i] {
			unsigned seed = 1 + i * 7919;
			for (int k = 0; k < 20000; k++) {
				seed = seed * 1103515245u + 12345u;
				std::uint64_t key = (seed >> 16) % 200;
				wrong += c.get(key) != long(key * 10);
			}
		});
	for (auto &th : t)
		th.join();
	int not_once = 0;
	for (int k = 0; k < 200; k++)
		not_once += db.calls[k].load() != 1;
	CHECK_EQ(wrong.load(), 0);
	CHECK_EQ(not_once, 0);
	CHECK_EQ(c.size(), 200u);
}

int main()
{
	watchdog(60);
	RUN(second_get_is_served_from_the_cache);
	RUN(sixteen_threads_one_load);
	RUN(loads_of_one_shard_run_in_parallel);
	RUN(a_failed_load_is_retried);
	RUN(stress_every_key_loaded_once);
	return check_summary();
}
