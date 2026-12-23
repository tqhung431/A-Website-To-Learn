// Tests for Lab 7.1 (C++), under ThreadSanitizer. Only the main thread calls CHECK.
#include <atomic>
#include <thread>
#include <vector>

#include "check.h"
#include "counter.hpp"
#include "watchdog.h"

TEST(each_shard_has_its_own_cache_line)
{
	CHECK_EQ(alignof(Shard), kCacheLine);
	CHECK_EQ(sizeof(Shard), kCacheLine);
	CHECK_EQ(sizeof(ShardedCounter), ShardedCounter::kShards * kCacheLine);
}

TEST(one_thread)
{
	ShardedCounter c;
	CHECK_EQ(c.read(), 0u);
	c.add(0, 5);
	c.add(3, 7);
	c.add(11, 1);
	CHECK_EQ(c.read(), 13u);
	CHECK_EQ(c.shard(3), 8u);
}

constexpr unsigned kAdders = 8;
constexpr int kAdds = 100000;

TEST(no_add_is_lost)
{
	ShardedCounter c;
	std::vector<std::thread> t;
	for (unsigned i = 0; i < kAdders; i++)
		t.emplace_back([&c, i] {
			for (int k = 0; k < kAdds; k++)
				c.add(i % 3, 1);
		});
	for (auto &th : t)
		th.join();
	CHECK_EQ(c.read(), std::uint64_t(kAdders) * kAdds);
}

TEST(reads_while_adding_only_go_up)
{
	ShardedCounter c;
	std::atomic<bool> done{ false };
	std::uint64_t bad = 0;
	std::thread watcher([&] {
		std::uint64_t last = 0;
		while (!done) {
			std::uint64_t v = c.read();
			bad += v < last || v > std::uint64_t(kAdders) * kAdds;
			last = v;
		}
	});
	std::vector<std::thread> t;
	for (unsigned i = 0; i < kAdders; i++)
		t.emplace_back([&c, i] {
			for (int k = 0; k < kAdds; k++)
				c.add(i, 1);
		});
	for (auto &th : t)
		th.join();
	done = true;
	watcher.join();
	CHECK_EQ(bad, 0u);
	CHECK_EQ(c.read(), std::uint64_t(kAdders) * kAdds);
}

int main()
{
	watchdog(60);
	RUN(each_shard_has_its_own_cache_line);
	RUN(one_thread);
	RUN(no_add_is_lost);
	RUN(reads_while_adding_only_go_up);
	return check_summary();
}
