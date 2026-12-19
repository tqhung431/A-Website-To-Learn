// Software timer queue on a binary min-heap: the structure an RTOS tick handler or an event
// loop uses to find "the next timer to fire" in O(1) and add/cancel in O(log n).
//
// No allocation: the caller passes an array of timer pointers as storage. Each timer
// remembers its index in the heap (idx), so cancel is O(log n) too.
#ifndef TIMERQ_HPP
#define TIMERQ_HPP

#include <cstddef>
#include <cstdint>
#include "span.hpp"

struct Timer {
	static constexpr std::size_t not_queued = SIZE_MAX;

	std::uint32_t expires = 0;   // tick at which the timer fires; may wrap around 2^32
	std::uint32_t seq = 0;       // set by add(): breaks ties, so equal deadlines fire in add order
	std::size_t idx = not_queued; // position in the heap
	void *data = nullptr;        // for the user
};

// Wrap-safe "a is earlier than b", like the kernel's time_before() for jiffies.
// Correct as long as the two ticks are less than 2^31 apart.
constexpr bool tick_before(std::uint32_t a, std::uint32_t b)
{
	return static_cast<std::int32_t>(a - b) < 0;
}

// Heap order: earlier deadline first; for equal deadlines, smaller seq first.
inline bool timer_less(const Timer &a, const Timer &b)
{
	if (a.expires != b.expires)
		return tick_before(a.expires, b.expires);
	return tick_before(a.seq, b.seq);
}

enum class AddResult { ok, already_queued, full };

class TimerQueue {
public:
	// Given (timerq_common.cpp). storage must not be empty (std::invalid_argument).
	explicit TimerQueue(lab::span<Timer *> storage);
	Timer *peek() const; // earliest timer, or nullptr
	bool check() const;  // heap property and idx fields valid?
	std::size_t size() const { return n_; }

	// Lab 4.1 (timerq.cpp).

	// Queue t to fire at `expires`.
	AddResult add(Timer &t, std::uint32_t expires);

	// Remove t from the queue. false if it is not queued (in this queue).
	bool cancel(Timer &t);

	// Remove and return the earliest timer if it has expired (expires <= now, wrap-safe),
	// else nullptr. Call in a loop from the tick handler.
	Timer *pop_expired(std::uint32_t now);

private:
	void place(std::size_t i, Timer &t); // heap_[i] = &t and t.idx = i: every move goes through here
	void sift_up(std::size_t i);
	void sift_down(std::size_t i);

	lab::span<Timer *> heap_; // heap_[0] fires first
	std::size_t n_ = 0;
	std::uint32_t next_seq_ = 0;
};

#endif
