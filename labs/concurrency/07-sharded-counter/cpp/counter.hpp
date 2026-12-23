// counter.hpp — Lab 7.1 (C++17): a sharded counter. You write add and read in counter.cpp,
// and the layout in shard.hpp. See the C header for the idea.
#ifndef COUNTER_HPP
#define COUNTER_HPP

#include <array>
#include <cstdint>

// <> not "": with make SOL=1, solution/shard.hpp must win over ./shard.hpp.
#include <shard.hpp>

class ShardedCounter {
public:
	static constexpr unsigned kShards = 8;

	void add(unsigned hint, std::uint64_t n); // to shard hint % kShards
	std::uint64_t read() const;               // the sum of the shards
	std::uint64_t shard(unsigned i) const { return shards_[i].value.load(); } // for the tests

private:
	std::array<Shard, kShards> shards_;
};

#endif
