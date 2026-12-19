#ifndef RING_HPP
#define RING_HPP

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include "span.hpp"

// Single-producer / single-consumer byte ring buffer, like the RX buffer between a UART
// interrupt handler (producer) and a reader thread (consumer).
//
// head_ and tail_ are free-running counters: they only ever increase and may wrap around
// 2^32. The slot of index i is buf_[i & mask_]. Because the size is a power of two,
// head_ - tail_ is the number of stored bytes even after wrap-around, and all slots are
// usable (no "one empty slot" trick needed).
//
// Only the producer writes head_; only the consumer writes tail_.
class Ring {
public:
	// storage.size() must be a power of two, 1 .. 2^31: otherwise std::invalid_argument.
	// The ring does not own the storage.
	explicit Ring(lab::span<std::uint8_t> storage);

	// Test hook: start both counters at `start` (e.g. just below UINT32_MAX). Empty ring only.
	void reset_to(std::uint32_t start);

	std::uint32_t mask() const { return mask_; }
	std::uint32_t count() const; // bytes stored
	std::uint32_t space() const; // bytes free

	bool put(std::uint8_t b);           // producer: false if full
	std::optional<std::uint8_t> get();  // consumer: std::nullopt if empty

	// Bulk versions: move up to src.size() / dst.size() bytes, return how many were moved.
	std::size_t write(lab::span<const std::uint8_t> src);
	std::size_t read(lab::span<std::uint8_t> dst);

private:
	std::uint8_t *buf_;
	std::uint32_t size_;
	std::uint32_t mask_;
	std::atomic<std::uint32_t> head_{ 0 }; // next index to write
	std::atomic<std::uint32_t> tail_{ 0 }; // next index to read
};

#endif
