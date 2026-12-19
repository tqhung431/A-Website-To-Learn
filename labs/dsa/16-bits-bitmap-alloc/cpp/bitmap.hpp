// bitmap.hpp — Lab 8.2: a bitmap allocator for contiguous, aligned ranges.
//
// Kernel equivalents: bitmap_set(), bitmap_clear(), find_next_bit(),
// find_next_zero_bit() and bitmap_find_next_zero_area() in lib/bitmap.c and
// lib/find_bit.c; CMA (mm/cma.c) keeps one bit per page this way.
//
// Bit n lives in map[n / bits_per_word], bit n % bits_per_word. Bits past size in
// the last word may hold anything: never report them.
#ifndef BITMAP_HPP
#define BITMAP_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include "span.hpp"
#include <vector>

using Word = std::uint64_t;
inline constexpr std::size_t bits_per_word = 64;

constexpr std::size_t words_for(std::size_t nbits)
{
	return (nbits + bits_per_word - 1) / bits_per_word;
}

// Index of the lowest set bit of w, which must not be 0 (the kernel's __ffs).
// C++20 has std::countr_zero in <bit>; the labs are C++17, so this uses the GCC/Clang builtin.
constexpr unsigned lowest_bit(Word w)
{
	return static_cast<unsigned>(__builtin_ctzll(w));
}

inline bool test_bit(std::size_t n, lab::span<const Word> map)
{
	return (map[n / bits_per_word] >> (n % bits_per_word)) & 1;
}

// Lab 8.2 (bitmap.cpp). Set or clear bits start .. start + len - 1.
void bitmap_set(lab::span<Word> map, std::size_t start, std::size_t len);
void bitmap_clear(lab::span<Word> map, std::size_t start, std::size_t len);

// Index of the first set (or clear) bit >= start, or size if there is none.
std::size_t find_next_bit(lab::span<const Word> map, std::size_t size, std::size_t start);
std::size_t find_next_zero_bit(lab::span<const Word> map, std::size_t size, std::size_t start);

// Lowest index >= start where nr clear bits begin, with (index & align_mask) == 0,
// and index + nr <= size. Returns size if there is none. align_mask is 2^k - 1.
std::size_t find_next_zero_area(lab::span<const Word> map, std::size_t size, std::size_t start,
				std::size_t nr, std::size_t align_mask);

// A pool of nbits units (pages), 1 bit each, 1 = in use. Owns its map.
class BitmapPool {
public:
	explicit BitmapPool(std::size_t nbits) : map_(words_for(nbits), 0), nbits_(nbits) {}

	// Lab 8.2. First fit of nr bits aligned to 2^align_order: the start index, or
	// nullopt if no such free range exists. Throws std::invalid_argument for nr == 0
	// or align_order >= bits_per_word (a caller bug, not a full pool).
	std::optional<std::size_t> alloc(std::size_t nr, unsigned align_order);

	// Lab 8.2. true, or false (nothing changed) if the range is empty, out of the pool,
	// or not all in use.
	bool free(std::size_t start, std::size_t nr);

	lab::span<const Word> map() const { return map_; }
	std::size_t size() const { return nbits_; }

private:
	std::vector<Word> map_;
	std::size_t nbits_;
};

#endif // BITMAP_HPP
