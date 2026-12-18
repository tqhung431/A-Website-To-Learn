#include <bit>
#include <stdexcept>

#include "bitmap.hpp"

// TODO (Lab 8.2).
//
// bitmap_set / bitmap_clear: first word with a mask from start % bits_per_word upward,
//     whole words with ~Word{0}, last word with a mask below end % bits_per_word.
// find_next_bit / find_next_zero_bit: look at a word at a time. For "zero", invert the
//     word. Mask off bits below start in the first word, skip words that are 0, then
//     std::countr_zero(w) (the kernel's __ffs) gives the bit. Never return a bit >= size,
//     and never read map[words_for(size)].
// find_next_zero_area: first zero >= start, round up to the alignment; if a set bit sits
//     inside [index, index + nr), search again from just after it.
// BitmapPool::alloc: throw std::invalid_argument for nr == 0 or align_order >= bits_per_word;
//     nullopt if there is no area.
// BitmapPool::free: false unless the whole range is inside the pool and in use.

void bitmap_set(std::span<Word> map, std::size_t start, std::size_t len)
{
	(void)map;
	(void)start;
	(void)len;
}

void bitmap_clear(std::span<Word> map, std::size_t start, std::size_t len)
{
	(void)map;
	(void)start;
	(void)len;
}

std::size_t find_next_bit(std::span<const Word> map, std::size_t size, std::size_t start)
{
	(void)map;
	(void)start;
	return size;
}

std::size_t find_next_zero_bit(std::span<const Word> map, std::size_t size, std::size_t start)
{
	(void)map;
	(void)start;
	return size;
}

std::size_t find_next_zero_area(std::span<const Word> map, std::size_t size, std::size_t start,
				std::size_t nr, std::size_t align_mask)
{
	(void)map;
	(void)start;
	(void)nr;
	(void)align_mask;
	return size;
}

std::optional<std::size_t> BitmapPool::alloc(std::size_t nr, unsigned align_order)
{
	(void)nr;
	(void)align_order;
	return std::nullopt;
}

bool BitmapPool::free(std::size_t start, std::size_t nr)
{
	(void)start;
	(void)nr;
	return false;
}
