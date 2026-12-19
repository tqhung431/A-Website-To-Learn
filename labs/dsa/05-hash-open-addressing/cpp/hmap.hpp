#ifndef HMAP_HPP
#define HMAP_HPP

#include <cstdint>
#include <optional>
#include "span.hpp"

// Fixed-capacity hash map uint32_t -> uint32_t with open addressing and linear probing.
// The caller owns the slot array (static storage, no heap), e.g. a table from CAN
// identifier to handler index in a firmware.
//
// Every slot is empty, used or deleted (a "tombstone"). Any key value is allowed,
// including 0 and UINT32_MAX, because the state is kept separately from the key.
enum class SlotState : std::uint8_t { empty = 0, used, deleted };

struct Slot {
	std::uint32_t key = 0;
	std::uint32_t value = 0;
	SlotState state = SlotState::empty;
};

// hash(key, bits) must return a value in [0, 2^bits).
using HashFn = std::uint32_t (*)(std::uint32_t key, unsigned bits);

// Low bits of the key: what `key % cap` does. Terrible for aligned keys.
std::uint32_t hash_identity(std::uint32_t key, unsigned bits);
// Multiplicative (Fibonacci) hashing, the same as hash_32() in include/linux/hash.h.
std::uint32_t hash_golden(std::uint32_t key, unsigned bits);

class HashMap {
public:
	// storage.size() must be a power of two between 4 and 2^24, otherwise
	// std::invalid_argument. Clears the storage (all slots empty).
	HashMap(lab::span<Slot> storage, HashFn hash);

	// Insert or update. false if inserting a NEW key would exceed max_used().
	bool put(std::uint32_t key, std::uint32_t value);

	// The value of key, or std::nullopt.
	std::optional<std::uint32_t> get(std::uint32_t key) const;

	// Remove key (leaves a tombstone). false if the key is absent.
	bool erase(std::uint32_t key);

	// Number of slots inspected by get(key), found or not. For statistics. (Given.)
	std::uint32_t probes(std::uint32_t key) const;

	std::uint32_t used() const { return used_; }         // used slots
	std::uint32_t deleted() const { return deleted_; }   // deleted slots
	std::uint32_t max_used() const { return max_used_; } // load limit: 3/4 of capacity

private:
	// The probe walk shared by put, get and erase.
	struct Found {
		std::optional<std::uint32_t> at;            // the used slot holding the key
		std::optional<std::uint32_t> first_deleted; // the first tombstone on the way
		std::optional<std::uint32_t> empty;         // the empty slot that ended the walk
	};
	Found find(std::uint32_t key) const;

	lab::span<Slot> slots_;
	std::uint32_t cap_;  // power of two
	unsigned bits_;      // cap_ == 1u << bits_
	std::uint32_t used_ = 0;
	std::uint32_t deleted_ = 0;
	std::uint32_t max_used_;
	HashFn hash_;
};

#endif
