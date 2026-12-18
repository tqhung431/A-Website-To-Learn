#ifndef FIXED_STACK_HPP
#define FIXED_STACK_HPP

#include <array>
#include <cstddef>
#include <optional>

// A stack with room for N items, stored inline (std::array): no heap, ever.
template <typename T, std::size_t N>
class FixedStack {
public:
	// false when full (the item is not stored).
	bool push(const T &x)
	{
		if (top_ == N)
			return false;
		items_[top_++] = x;
		return true;
	}

	// The top item, removed; std::nullopt when empty.
	std::optional<T> pop()
	{
		if (top_ == 0)
			return std::nullopt;
		return items_[--top_];
	}

	// The top item without removing it; std::nullopt when empty.
	std::optional<T> peek() const
	{
		if (top_ == 0)
			return std::nullopt;
		return items_[top_ - 1];
	}

	std::size_t size() const { return top_; }

private:
	std::array<T, N> items_{};
	std::size_t top_ = 0; // number of items; items_[top_ - 1] is the top
};

#endif
