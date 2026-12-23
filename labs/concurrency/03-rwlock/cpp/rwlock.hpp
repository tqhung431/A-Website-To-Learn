// rwlock.hpp — Lab 3.1 (C++17): a writer-preferring reader-writer lock from one std::mutex
// and two std::condition_variable. The member names make it work with std::shared_lock
// (lock_shared / unlock_shared) and std::unique_lock / std::lock_guard (lock / unlock),
// like std::shared_mutex. You write the four functions in rwlock.cpp.
#ifndef RWLOCK_HPP
#define RWLOCK_HPP

#include <condition_variable>
#include <mutex>

class RwLock {
public:
	void lock_shared();   // wait while a writer holds the lock OR a writer is waiting
	void unlock_shared();
	void lock();          // wait while a writer or any reader holds the lock
	void unlock();

	// For the tests: the state right now (read under the mutex).
	int readers() const { std::lock_guard<std::mutex> g(m_); return readers_; }
	bool writer() const { std::lock_guard<std::mutex> g(m_); return writer_; }
	int waiting_writers() const { std::lock_guard<std::mutex> g(m_); return waiting_writers_; }

private:
	mutable std::mutex m_;               // protects the three fields below
	std::condition_variable readers_ok_; // readers wait here
	std::condition_variable writer_ok_;  // writers wait here
	int readers_ = 0;
	int waiting_writers_ = 0;
	bool writer_ = false;
};

#endif
