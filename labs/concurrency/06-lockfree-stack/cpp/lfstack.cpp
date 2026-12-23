// lfstack.cpp — Lab 6.1. The starter reads the head and then simply stores a new one (no
// CAS, no tag): fine in one thread, broken in two. Rewrite push and pop with
// compare_exchange_weak loops; see the C version's TODOs for the exact steps and orders.
#include "lfstack.hpp"

void LockFreeStack::push(std::uint32_t idx)
{
	// TODO: old = head_ (relaxed); do { next_[idx] = index_of(old) (relaxed);
	//       } while (!head_.compare_exchange_weak(old, pack(tag_of(old) + 1, idx),
	//                std::memory_order_release, std::memory_order_relaxed));
	std::uint64_t old = head_.load(std::memory_order_relaxed);
	next_[idx].store(index_of(old), std::memory_order_relaxed);
	head_.store(pack(0, idx), std::memory_order_release);
}

std::uint32_t LockFreeStack::pop()
{
	// TODO: old = head_ (acquire); loop { top = index_of(old); empty -> kEmpty;
	//       nxt = next_[top] (relaxed); hook();
	//       if (head_.compare_exchange_weak(old, pack(tag_of(old) + 1, nxt),
	//           std::memory_order_acquire, std::memory_order_acquire)) return top; }
	std::uint64_t old = head_.load(std::memory_order_acquire);
	std::uint32_t top = index_of(old);
	if (top == kEmpty)
		return kEmpty;
	std::uint32_t nxt = next_[top].load(std::memory_order_relaxed);
	hook();
	head_.store(pack(0, nxt), std::memory_order_release);
	return top;
}
