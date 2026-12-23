// counter.cpp — Lab 7.1. The starter adds to shard 0 with a separate load and store.
#include "counter.hpp"

void ShardedCounter::add(unsigned hint, std::uint64_t n)
{
	// TODO: shards_[hint % kShards].value.fetch_add(n, std::memory_order_relaxed);
	(void)hint;
	auto &v = shards_[0].value;
	v.store(v.load(std::memory_order_relaxed) + n, std::memory_order_relaxed);
}

std::uint64_t ShardedCounter::read() const
{
	// TODO: sum value.load(std::memory_order_relaxed) over every shard.
	return shards_[0].value.load(std::memory_order_relaxed);
}
