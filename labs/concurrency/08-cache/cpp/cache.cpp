// cache.cpp — Lab 8.1. The starter caches nothing: it calls the loader on every request.
#include "cache.hpp"

std::optional<long> Cache::get(std::uint64_t key)
{
	// TODO. Shard &s = shards_[key % kShards]; std::unique_lock lk(s.m); then loop:
	//   auto it = s.map.find(key);
	//   absent  -> s.map.emplace(key, Entry{}) (not ready: "I am loading it"), lk.unlock(),
	//              auto v = load_(key), lk.lock(); if v: entry ready = true, value = *v;
	//              else s.map.erase(key); s.loaded.notify_all(); return v;
	//   ready   -> return it->second.value;
	//   loading -> s.loaded.wait(lk); and go round again (find AGAIN: on a failed load the
	//              entry was erased, and the iterator `it` is no longer valid).
	// After relocking, look the entry up by key: an iterator kept across the unlock may
	// be invalid (another thread's insert can rehash the map, an erase destroys the node).
	return load_(key);
}
