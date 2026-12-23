// shard.hpp — Lab 7.1, reference solution: one cache line per shard.
#ifndef SHARD_HPP
#define SHARD_HPP

#include <atomic>
#include <cstddef>
#include <cstdint>

constexpr std::size_t kCacheLine = 64;

struct alignas(kCacheLine) Shard {
	std::atomic<std::uint64_t> value{ 0 };
};

#endif
