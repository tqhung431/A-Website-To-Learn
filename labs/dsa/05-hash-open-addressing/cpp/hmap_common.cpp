// Given code: hash functions, the constructor and the probe counter used by the tests.
#include <algorithm>
#include <stdexcept>

#include "hmap.hpp"

static constexpr std::uint32_t golden_ratio_32 = 0x61C88647u; // 2^32 / phi, as in include/linux/hash.h

std::uint32_t hash_identity(std::uint32_t key, unsigned bits)
{
	return key & ((1u << bits) - 1);
}

std::uint32_t hash_golden(std::uint32_t key, unsigned bits)
{
	// Multiply, then keep the HIGH bits: they depend on every bit of the key.
	return (std::uint32_t)(key * golden_ratio_32) >> (32 - bits);
}

static std::uint32_t checked_cap(std::size_t cap)
{
	if (cap < 4 || cap > (1u << 24) || (cap & (cap - 1)))
		throw std::invalid_argument("HashMap: capacity must be a power of two, 4 .. 2^24");
	return (std::uint32_t)cap;
}

static unsigned log2_of(std::uint32_t cap)
{
	unsigned bits = 0;

	while ((1u << bits) < cap)
		bits++;
	return bits;
}

HashMap::HashMap(std::span<Slot> storage, HashFn hash)
	: slots_(storage), cap_(checked_cap(storage.size())), bits_(log2_of(cap_)),
	  max_used_(cap_ / 4 * 3), hash_(hash)
{
	if (!hash)
		throw std::invalid_argument("HashMap: no hash function");
	std::fill(slots_.begin(), slots_.end(), Slot{});
}

std::uint32_t HashMap::probes(std::uint32_t key) const
{
	std::uint32_t i = hash_(key, bits_), n = 0;

	while (n < cap_) {
		const Slot &s = slots_[i];

		n++;
		if (s.state == SlotState::empty || (s.state == SlotState::used && s.key == key))
			break;
		i = (i + 1) & (cap_ - 1);
	}
	return n;
}
