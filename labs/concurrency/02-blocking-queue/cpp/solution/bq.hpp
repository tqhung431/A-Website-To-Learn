// bq.hpp — Lab 2.1, reference solution.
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

	bool push(T item)
	{
		std::unique_lock<std::mutex> lk(m_);
		not_full_.wait(lk, [&] { return items_.size() < cap_ || closed_; });
		if (closed_)
			return false;
		items_.push_back(std::move(item));
		not_empty_.notify_one();
		return true;
	}

	std::optional<T> pop()
	{
		std::unique_lock<std::mutex> lk(m_);
		not_empty_.wait(lk, [&] { return !items_.empty() || closed_; });
		if (items_.empty())
			return std::nullopt; // closed and drained
		T item = std::move(items_.front());
		items_.pop_front();
		not_full_.notify_one();
		return item;
	}

	void close()
	{
		{
			std::lock_guard<std::mutex> g(m_);
			closed_ = true;
		}
		not_empty_.notify_all(); // notifying after unlocking is allowed, and saves the
		not_full_.notify_all();  // woken threads from waiting for the mutex right away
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
