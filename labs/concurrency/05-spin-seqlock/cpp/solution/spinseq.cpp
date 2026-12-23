// spinseq.cpp — Lab 5.1, reference solution.
#include "spinseq.hpp"

bool SpinLock::try_lock()
{
	return !locked_.exchange(true, std::memory_order_acquire);
}

void SpinLock::lock()
{
	for (;;) {
		if (!locked_.exchange(true, std::memory_order_acquire))
			return;
		while (locked_.load(std::memory_order_relaxed))
			spin_pause();
	}
}

void SpinLock::unlock()
{
	locked_.store(false, std::memory_order_release);
}

void SeqPair::write(long x, long y)
{
	unsigned s = seq_.load(std::memory_order_relaxed);
	seq_.store(s + 1, std::memory_order_relaxed);
	x_.store(x, std::memory_order_release);
	y_.store(y, std::memory_order_release);
	seq_.store(s + 2, std::memory_order_release);
}

std::pair<long, long> SeqPair::read(unsigned *retries) const
{
	for (unsigned n = 0;; n++) {
		unsigned s1 = seq_.load(std::memory_order_acquire);
		if (s1 & 1) {
			spin_pause();
			continue;
		}
		long x = x_.load(std::memory_order_acquire);
		long y = y_.load(std::memory_order_acquire);
		if (seq_.load(std::memory_order_relaxed) == s1) {
			if (retries)
				*retries = n;
			return { x, y };
		}
	}
}
