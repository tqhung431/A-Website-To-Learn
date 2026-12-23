// cache.cpp — Lab 8.1, reference solution.
#include "cache.hpp"

std::optional<long> Cache::get(std::uint64_t key)
{
	Shard &s = shards_[key % kShards];
	std::unique_lock<std::mutex> lk(s.m);
	for (;;) {
		auto it = s.map.find(key);
		if (it == s.map.end()) {
			s.map.emplace(key, Entry{});
			lk.unlock();
			std::optional<long> v = load_(key); // no lock held
			lk.lock();
			if (v) {
				Entry &e = s.map.at(key); // only this thread erases a loading entry
				e.ready = true;
				e.value = *v;
			} else {
				s.map.erase(key);
			}
			s.loaded.notify_all();
			return v;
		}
		if (it->second.ready)
			return it->second.value;
		s.loaded.wait(lk); // then look the key up again
	}
}
