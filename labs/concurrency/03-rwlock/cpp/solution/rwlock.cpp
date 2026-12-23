// rwlock.cpp — Lab 3.1, reference solution.
#include "rwlock.hpp"

void RwLock::lock_shared()
{
	std::unique_lock<std::mutex> lk(m_);
	readers_ok_.wait(lk, [&] { return !writer_ && waiting_writers_ == 0; });
	++readers_;
}

void RwLock::unlock_shared()
{
	std::lock_guard<std::mutex> g(m_);
	if (--readers_ == 0)
		writer_ok_.notify_one();
}

void RwLock::lock()
{
	std::unique_lock<std::mutex> lk(m_);
	++waiting_writers_;
	writer_ok_.wait(lk, [&] { return !writer_ && readers_ == 0; });
	--waiting_writers_;
	writer_ = true;
}

void RwLock::unlock()
{
	std::lock_guard<std::mutex> g(m_);
	writer_ = false;
	if (waiting_writers_ > 0)
		writer_ok_.notify_one();
	else
		readers_ok_.notify_all();
}
