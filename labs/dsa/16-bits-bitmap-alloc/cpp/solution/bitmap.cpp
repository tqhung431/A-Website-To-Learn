#include <bit>
#include <stdexcept>

#include "bitmap.hpp"

// Mask of the bits from position start % bits_per_word up to the top of the word.
static Word first_word_mask(std::size_t start)
{
	return ~Word{ 0 } << (start % bits_per_word);
}

// Mask of the bits below position end % bits_per_word; all ones if end is word-aligned.
static Word last_word_mask(std::size_t end)
{
	return ~Word{ 0 } >> (-end % bits_per_word);
}

void bitmap_set(std::span<Word> map, std::size_t start, std::size_t len)
{
	std::size_t end = start + len, i = start / bits_per_word;
	Word mask = first_word_mask(start);

	if (!len)
		return;
	// Whole words in the middle are one store each, not bits_per_word of them.
	while (i < (end - 1) / bits_per_word) {
		map[i++] |= mask;
		mask = ~Word{ 0 };
	}
	map[i] |= mask & last_word_mask(end);
}

void bitmap_clear(std::span<Word> map, std::size_t start, std::size_t len)
{
	std::size_t end = start + len, i = start / bits_per_word;
	Word mask = first_word_mask(start);

	if (!len)
		return;
	while (i < (end - 1) / bits_per_word) {
		map[i++] &= ~mask;
		mask = ~Word{ 0 };
	}
	map[i] &= ~(mask & last_word_mask(end));
}

// One routine for both searches: invert = ~0 turns "find zero" into "find one".
static std::size_t find_next(std::span<const Word> map, std::size_t size, std::size_t start, Word invert)
{
	if (start >= size)
		return size;

	std::size_t i = start / bits_per_word;
	Word w = (map[i] ^ invert) & first_word_mask(start);

	while (!w) {
		if (++i >= words_for(size))
			return size;
		w = map[i] ^ invert;
	}
	start = i * bits_per_word + static_cast<std::size_t>(std::countr_zero(w));
	return start < size ? start : size; // the hit may be padding past size
}

std::size_t find_next_bit(std::span<const Word> map, std::size_t size, std::size_t start)
{
	return find_next(map, size, start, 0);
}

std::size_t find_next_zero_bit(std::span<const Word> map, std::size_t size, std::size_t start)
{
	return find_next(map, size, start, ~Word{ 0 });
}

std::size_t find_next_zero_area(std::span<const Word> map, std::size_t size, std::size_t start,
				std::size_t nr, std::size_t align_mask)
{
	for (;;) {
		std::size_t index = (find_next_zero_bit(map, size, start) + align_mask) & ~align_mask;

		if (index >= size || nr > size - index) // not index + nr > size: no overflow
			return size;

		std::size_t end = index + nr, busy = find_next_bit(map, end, index);

		if (busy >= end)
			return index;
		start = busy + 1; // every aligned start up to busy overlaps it
	}
}

std::optional<std::size_t> BitmapPool::alloc(std::size_t nr, unsigned align_order)
{
	if (!nr || align_order >= bits_per_word)
		throw std::invalid_argument("BitmapPool::alloc: nr == 0 or alignment too large");

	std::size_t start = find_next_zero_area(map_, nbits_, 0, nr, (std::size_t{ 1 } << align_order) - 1);

	if (start >= nbits_)
		return std::nullopt;
	bitmap_set(map_, start, nr);
	return start;
}

bool BitmapPool::free(std::size_t start, std::size_t nr)
{
	if (!nr || start >= nbits_ || nr > nbits_ - start)
		return false;
	// Freeing something that is not allocated is a bug in the caller: refuse it.
	if (find_next_zero_bit(map_, start + nr, start) < start + nr)
		return false;
	bitmap_clear(map_, start, nr);
	return true;
}
