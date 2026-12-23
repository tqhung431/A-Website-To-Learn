// counter.cpp — Lab 7.1, reference solution.
#include "counter.hpp"

void ShardedCounter::add(unsigned hint, std::uint64_t n)
{
	shards_[hint % kShards].value.fetch_add(n, std::memory_order_relaxed);
}

std::uint64_t ShardedCounter::read() const
{
	std::uint64_t sum = 0;
	for (const auto &s : shards_)
		sum += s.value.load(std::memory_order_relaxed);
	return sum;
}
