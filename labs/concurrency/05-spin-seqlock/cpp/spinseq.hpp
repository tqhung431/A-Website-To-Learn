// spinseq.hpp — Lab 5.1 (C++17): a spinlock and a seqlock on std::atomic.
// SpinLock has lock / unlock / try_lock, so std::lock_guard and std::unique_lock work.
// You write the member functions in spinseq.cpp.
#ifndef SPINSEQ_HPP
#define SPINSEQ_HPP

#include <atomic>
#include <cstdint>
#include <utility>

inline void spin_pause()
{
#if defined(__x86_64__) || defined(__i386__)
	__builtin_ia32_pause();
#elif defined(__aarch64__)
	__asm__ volatile("yield");
#endif
}

class SpinLock {
public:
	bool try_lock(); // true if this call took the lock
	void lock();
	void unlock();

private:
	std::atomic<bool> locked_{ false };
};

// A seqlock protecting a pair of numbers. One writer at a time; readers never block it.
class SeqPair {
public:
	void write(long x, long y);
	// A consistent (x, y), and how many times the read had to retry.
	std::pair<long, long> read(unsigned *retries = nullptr) const;
	unsigned seq() const { return seq_.load(); } // for the tests

private:
	std::atomic<unsigned> seq_{ 0 }; // even: stable; odd: a write is in progress
	std::atomic<long> x_{ 0 }, y_{ 0 };
};

#endif
