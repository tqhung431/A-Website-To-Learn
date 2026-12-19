#include <algorithm>
#include <stdexcept>

#include "ring.hpp"

static std::uint32_t checked_size(std::size_t n)
{
	if (n == 0 || (n & (n - 1)) != 0 || n > (std::size_t{ 1 } << 31))
		throw std::invalid_argument("Ring: size must be a power of two, at most 2^31");
	return static_cast<std::uint32_t>(n);
}

Ring::Ring(lab::span<std::uint8_t> storage)
	: buf_(storage.data()), size_(checked_size(storage.size())), mask_(size_ - 1)
{
}

void Ring::reset_to(std::uint32_t start)
{
	head_.store(start);
	tail_.store(start);
}

// TODO (Lab 2.2). Rules for the memory orders:
//  - The side that OWNS a counter reads it with std::memory_order_relaxed.
//  - Reading the OTHER side's counter uses std::memory_order_acquire.
//  - Publishing your own counter AFTER touching buf_ uses std::memory_order_release.

std::uint32_t Ring::count() const
{
	// TODO: head - tail (unsigned subtraction handles wrap-around).
	return 0;
}

std::uint32_t Ring::space() const
{
	// TODO
	return 0;
}

bool Ring::put(std::uint8_t b)
{
	// TODO: full if head - tail == size_; else buf_[head & mask_] = b; publish head + 1.
	(void)b;
	return false;
}

std::optional<std::uint8_t> Ring::get()
{
	// TODO: empty if head == tail; else read buf_[tail & mask_]; publish tail + 1.
	return std::nullopt;
}

std::size_t Ring::write(lab::span<const std::uint8_t> src)
{
	// TODO: copy min(src.size(), space) bytes with at most two std::copy_n calls (the data
	// may wrap past the end of buf_), then publish head once.
	(void)src;
	return 0;
}

std::size_t Ring::read(lab::span<std::uint8_t> dst)
{
	// TODO: mirror image of write().
	(void)dst;
	return 0;
}
