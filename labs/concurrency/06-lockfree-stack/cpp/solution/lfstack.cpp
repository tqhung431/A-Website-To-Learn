// lfstack.cpp — Lab 6.1, reference solution.
#include "lfstack.hpp"

void LockFreeStack::push(std::uint32_t idx)
{
	std::uint64_t old = head_.load(std::memory_order_relaxed);
	do {
		next_[idx].store(index_of(old), std::memory_order_relaxed);
	} while (!head_.compare_exchange_weak(old, pack(tag_of(old) + 1, idx), std::memory_order_release,
					      std::memory_order_relaxed));
}

std::uint32_t LockFreeStack::pop()
{
	std::uint64_t old = head_.load(std::memory_order_acquire);
	for (;;) {
		std::uint32_t top = index_of(old);
		if (top == kEmpty)
			return kEmpty;
		std::uint32_t nxt = next_[top].load(std::memory_order_relaxed);
		hook();
		if (head_.compare_exchange_weak(old, pack(tag_of(old) + 1, nxt), std::memory_order_acquire,
						std::memory_order_acquire))
			return top;
	}
}
