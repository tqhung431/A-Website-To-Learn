// shard.hpp — Lab 7.1 (C++17). YOU EDIT THIS FILE TOO: give every Shard its own 64-byte
// cache line, e.g. `struct alignas(kCacheLine) Shard`. The tests check alignof and sizeof.
// (C++17 also has std::hardware_destructive_interference_size in <new>; GCC warns when a
// header uses it, because its value may differ between compiler flags, so we name 64.)
#ifndef SHARD_HPP
#define SHARD_HPP

#include <atomic>
#include <cstddef>
#include <cstdint>

constexpr std::size_t kCacheLine = 64;

struct Shard {
	std::atomic<std::uint64_t> value{ 0 };
};

#endif
