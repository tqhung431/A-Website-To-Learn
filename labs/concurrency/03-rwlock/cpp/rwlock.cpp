// rwlock.cpp — Lab 3.1. The four functions are empty: they let every thread in. Write them.
#include "rwlock.hpp"

void RwLock::lock_shared()
{
	// TODO: std::unique_lock<std::mutex> lk(m_);
	//       readers_ok_.wait(lk, [&] { return !writer_ && waiting_writers_ == 0; });
	//       ++readers_;
}

void RwLock::unlock_shared()
{
	// TODO: under the mutex, --readers_; if it reached 0, writer_ok_.notify_one().
}

void RwLock::lock()
{
	// TODO: under the mutex: ++waiting_writers_; wait on writer_ok_ until
	//       !writer_ && readers_ == 0; --waiting_writers_; writer_ = true.
}

void RwLock::unlock()
{
	// TODO: under the mutex: writer_ = false; if waiting_writers_ > 0 notify_one on
	//       writer_ok_, else notify_all on readers_ok_ (every waiting reader may go).
}
