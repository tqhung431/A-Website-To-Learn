// pool.cpp — Lab 4.1, reference solution.
#include "pool.hpp"

ThreadPool::~ThreadPool()
{
	{
		std::lock_guard<std::mutex> g(m_);
		stopping_ = true;
	}
	has_work_.notify_all();
	for (auto &t : threads_)
		t.join();
}

void ThreadPool::enqueue(std::function<void()> job)
{
	{
		std::lock_guard<std::mutex> g(m_);
		if (stopping_)
			throw std::runtime_error("ThreadPool: submit after shutdown");
		queue_.push_back(std::move(job));
		++pending_;
	}
	has_work_.notify_one();
}

void ThreadPool::worker()
{
	std::unique_lock<std::mutex> lk(m_);
	for (;;) {
		has_work_.wait(lk, [&] { return !queue_.empty() || stopping_; });
		if (queue_.empty())
			return; // stopping, and nothing left to run
		std::function<void()> job = std::move(queue_.front());
		queue_.pop_front();
		lk.unlock();
		job(); // outside the lock
		job = nullptr; // destroy what the job captured before reporting it finished
		lk.lock();
		if (--pending_ == 0)
			all_done_.notify_all();
	}
}

void ThreadPool::wait()
{
	std::unique_lock<std::mutex> lk(m_);
	all_done_.wait(lk, [&] { return pending_ == 0; });
}
