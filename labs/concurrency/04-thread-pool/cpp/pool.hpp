// pool.hpp — Lab 4.1 (C++17): a fixed-size thread pool. submit() returns a std::future,
// so callers get results and exceptions back. You write enqueue, worker, wait and the
// destructor in pool.cpp.
#ifndef POOL_HPP
#define POOL_HPP

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <vector>

class ThreadPool {
public:
	// Given: start n (1..64) workers, each running worker(). Throws std::invalid_argument.
	explicit ThreadPool(unsigned n)
	{
		if (n == 0 || n > 64)
			throw std::invalid_argument("ThreadPool: 1..64 threads");
		for (unsigned i = 0; i < n; i++)
			threads_.emplace_back([this] { worker(); });
	}
	ThreadPool(const ThreadPool &) = delete;
	ThreadPool &operator=(const ThreadPool &) = delete;

	// Run the tasks still queued, stop the workers and join them.
	~ThreadPool();

	// Given: queue f() and return a future for its result (or its exception).
	template <typename F>
	auto submit(F f) -> std::future<std::invoke_result_t<F>>
	{
		using R = std::invoke_result_t<F>;
		// packaged_task is move-only; std::function needs a copyable callable: share it.
		auto task = std::make_shared<std::packaged_task<R()>>(std::move(f));
		std::future<R> result = task->get_future();
		enqueue([task] { (*task)(); });
		return result;
	}

	// Wait until every task submitted so far has finished (queued + running == 0).
	void wait();

private:
	void enqueue(std::function<void()> job); // throws std::runtime_error once stopping
	void worker();                           // the body of every worker thread

	std::mutex m_;                        // protects the four fields below
	std::condition_variable has_work_;    // workers wait here: "a job, or stopping"
	std::condition_variable all_done_;    // wait() waits here: "pending_ == 0"
	std::deque<std::function<void()>> queue_;
	std::size_t pending_ = 0;             // queued + running
	bool stopping_ = false;
	std::vector<std::thread> threads_;    // written only by the constructor
};

#endif
