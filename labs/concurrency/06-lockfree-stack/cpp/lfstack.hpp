// lfstack.hpp — Lab 6.1 (C++17): a lock-free Treiber stack of node indices with a tagged
// head (tag in the high 32 bits, top index + 1 in the low 32). You write push and pop in
// lfstack.cpp. See the C header for the full story.
#ifndef LFSTACK_HPP
#define LFSTACK_HPP

#include <atomic>
#include <cstdint>
#include <memory>

class LockFreeStack {
public:
	static constexpr std::uint32_t kEmpty = UINT32_MAX;

	explicit LockFreeStack(std::uint32_t n) : next_(new std::atomic<std::uint32_t>[n ? n : 1])
	{
		for (std::uint32_t i = 0; i < n; i++)
			next_[i].store(kEmpty, std::memory_order_relaxed);
	}

	void push(std::uint32_t idx);  // idx is owned by the caller, not on the stack
	std::uint32_t pop();           // kEmpty if empty
	std::uint64_t head() const { return head_.load(); } // for the tests

	static std::uint64_t pack(std::uint32_t tag, std::uint32_t index)
	{
		return (std::uint64_t(tag) << 32) | std::uint32_t(index + 1);
	}
	static std::uint32_t index_of(std::uint64_t h) { return std::uint32_t(h) - 1; }
	static std::uint32_t tag_of(std::uint64_t h) { return std::uint32_t(h >> 32); }

	// Test hook: pop() calls hook() once per attempt, after reading next, before its CAS.
	static inline void (*pop_hook)() = nullptr;
	static void hook()
	{
		if (pop_hook)
			pop_hook();
	}

private:
	std::atomic<std::uint64_t> head_{ pack(0, kEmpty) };
	std::unique_ptr<std::atomic<std::uint32_t>[]> next_;
};

#endif
