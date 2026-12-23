// bq.hpp — Lab 2.1 (C++17): a bounded blocking queue of any type T, in one header.
// push waits while full; pop waits while empty; close() wakes every waiter. You write
// push, pop and close below (see the TODOs).
#ifndef BQ_HPP
#define BQ_HPP

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

template <typename T>
class BlockingQueue {
public:
	explicit BlockingQueue(std::size_t capacity) : cap_(capacity)
	{
		if (capacity == 0)
			throw std::invalid_argument("BlockingQueue: capacity must be at least 1");
	}

	std::size_t size() const
	{
		std::lock_guard<std::mutex> g(m_);
		return items_.size();
	}

	// Add `item` at the back, waiting while the queue is full. false if the queue is (or
	// becomes, while waiting) closed: the item is then not added.
	bool push(T item)
	{
		// TODO: std::unique_lock<std::mutex> lk(m_);
		//       not_full_.wait(lk, [&] { return items_.size() < cap_ || closed_; });
		//       The predicate form loops for you: it re-checks after every wake-up,
		//       including spurious ones and ones where another thread got there first.
		//       If closed_, return false. Else items_.push_back(std::move(item)),
		//       not_empty_.notify_one(), return true.
		(void)item;
		return false;
	}

	// The front item, waiting while the queue is empty and open. std::nullopt once the
	// queue is closed AND empty.
	std::optional<T> pop()
	{
		// TODO: the mirror image: wait on not_empty_ for "!items_.empty() || closed_",
		// return std::nullopt if still empty, else move the front out, pop_front(),
		// not_full_.notify_one().
		return std::nullopt;
	}

	// No more pushes. Wake every waiting thread; queued items can still be popped.
	void close()
	{
		// TODO: set closed_ under the lock, then notify_all() on BOTH condition variables.
	}

private:
	mutable std::mutex m_;               // protects everything below
	std::condition_variable not_empty_;  // wait here for "an item, or closed"
	std::condition_variable not_full_;   // wait here for "a free slot, or closed"
	std::deque<T> items_;
	std::size_t cap_;
	bool closed_ = false;
};

#endif
