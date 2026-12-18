#include "search.hpp"

std::optional<std::size_t> linear_search(std::span<const std::int32_t> a, std::int32_t key)
{
	for (std::size_t i = 0; i < a.size(); i++)
		if (a[i] == key)
			return i;
	return std::nullopt;
}

std::optional<std::size_t> binary_search(std::span<const std::int32_t> a, std::int32_t key)
{
	// TODO (Lab 0.1): implement binary search on the half-open range [lo, hi).
	//  - Start with lo = 0, hi = a.size().
	//  - Compute the middle as lo + (hi - lo) / 2, never (lo + hi) / 2.
	//  - Loop while lo < hi; return std::nullopt when the range is empty.
	(void)a;
	(void)key;
	return std::nullopt;
}
