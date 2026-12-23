// spinseq.cpp — Lab 5.1. The starter spinlock does not lock and the starter seqlock ignores
// the sequence number. Use explicit std::memory_order arguments, as in the C version.
#include "spinseq.hpp"

bool SpinLock::try_lock()
{
	// TODO: !locked_.exchange(true, std::memory_order_acquire)
	(void)locked_; // only so that the starter compiles with clang; delete it
	return true;
}

void SpinLock::lock()
{
	// TODO: test-and-test-and-set: exchange(true, acquire); if it was already true, spin
	// on load(relaxed) with spin_pause() until it reads false, then try again.
}

void SpinLock::unlock()
{
	// TODO: locked_.store(false, std::memory_order_release)
}

void SeqPair::write(long x, long y)
{
	// TODO: s = seq_ (relaxed); seq_ = s + 1 (relaxed); x_, y_ stores (release);
	//       seq_ = s + 2 (release).
	x_.store(x, std::memory_order_relaxed);
	y_.store(y, std::memory_order_relaxed);
}

std::pair<long, long> SeqPair::read(unsigned *retries) const
{
	// TODO: loop: s1 = seq_ (acquire); odd -> spin_pause(), retry; x, y (acquire);
	//       s2 = seq_ (relaxed); s1 == s2 -> return. Count the retries in *retries.
	if (retries)
		*retries = 0;
	return { x_.load(std::memory_order_relaxed), y_.load(std::memory_order_relaxed) };
}
