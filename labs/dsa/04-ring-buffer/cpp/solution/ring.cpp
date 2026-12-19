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

std::uint32_t Ring::count() const
{
	std::uint32_t head = head_.load(std::memory_order_acquire);
	std::uint32_t tail = tail_.load(std::memory_order_acquire);

	return head - tail; // modulo 2^32: correct even after the counters wrap
}

std::uint32_t Ring::space() const
{
	return size_ - count();
}

bool Ring::put(std::uint8_t b)
{
	std::uint32_t head = head_.load(std::memory_order_relaxed); // ours
	std::uint32_t tail = tail_.load(std::memory_order_acquire); // theirs

	if (head - tail == size_)
		return false;
	buf_[head & mask_] = b;
	// release: the byte above becomes visible before the new head does
	head_.store(head + 1, std::memory_order_release);
	return true;
}

std::optional<std::uint8_t> Ring::get()
{
	std::uint32_t tail = tail_.load(std::memory_order_relaxed); // ours
	std::uint32_t head = head_.load(std::memory_order_acquire); // theirs

	if (head == tail)
		return std::nullopt;
	std::uint8_t b = buf_[tail & mask_];
	// release: we finished reading the slot before handing it back
	tail_.store(tail + 1, std::memory_order_release);
	return b;
}

std::size_t Ring::write(lab::span<const std::uint8_t> src)
{
	std::uint32_t head = head_.load(std::memory_order_relaxed);
	std::uint32_t tail = tail_.load(std::memory_order_acquire);
	std::uint32_t off = head & mask_;
	std::uint32_t n = static_cast<std::uint32_t>(std::min<std::size_t>(src.size(), size_ - (head - tail)));
	std::uint32_t first = std::min(n, size_ - off); // bytes until the end of buf_

	std::copy_n(src.data(), first, buf_ + off);
	std::copy_n(src.data() + first, n - first, buf_); // wrapped part, may be 0 bytes
	head_.store(head + n, std::memory_order_release);
	return n;
}

std::size_t Ring::read(lab::span<std::uint8_t> dst)
{
	std::uint32_t tail = tail_.load(std::memory_order_relaxed);
	std::uint32_t head = head_.load(std::memory_order_acquire);
	std::uint32_t off = tail & mask_;
	std::uint32_t n = static_cast<std::uint32_t>(std::min<std::size_t>(dst.size(), head - tail));
	std::uint32_t first = std::min(n, size_ - off);

	std::copy_n(buf_ + off, first, dst.data());
	std::copy_n(buf_, n - first, dst.data() + first);
	tail_.store(tail + n, std::memory_order_release);
	return n;
}
