// cache.hpp — Lab 8.1 (C++17): a sharded read-through cache with single-flight loads.
// The loader returns std::optional<long>: nullopt means "the load failed". You write get()
// in cache.cpp. See the C header for the three rules the tests check.
#ifndef CACHE_HPP
#define CACHE_HPP

#include <array>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <unordered_map>

class Cache {
public:
	using Loader = std::function<std::optional<long>(std::uint64_t)>; // called with no lock held
	static constexpr std::size_t kShards = 8;

	explicit Cache(Loader load) : load_(std::move(load)) {}

	std::optional<long> get(std::uint64_t key); // nullopt if the load failed

	std::size_t size() // entries, loading or ready (for the tests)
	{
		std::size_t n = 0;
		for (auto &s : shards_) {
			std::lock_guard<std::mutex> g(s.m);
			n += s.map.size();
		}
		return n;
	}

private:
	struct Entry {
		bool ready = false; // false: a thread is loading it right now
		long value = 0;
	};
	struct Shard {
		std::mutex m;                    // protects map and every Entry in it
		std::condition_variable loaded;  // notify_all when a load finishes or fails
		std::unordered_map<std::uint64_t, Entry> map;
	};

	Loader load_;
	std::array<Shard, kShards> shards_;
};

#endif
