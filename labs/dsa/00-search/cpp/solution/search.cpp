#include "search.hpp"

std::optional<std::size_t> linear_search(lab::span<const std::int32_t> a, std::int32_t key)
{
	for (std::size_t i = 0; i < a.size(); i++)
		if (a[i] == key)
			return i;
	return std::nullopt;
}

std::optional<std::size_t> binary_search(lab::span<const std::int32_t> a, std::int32_t key)
{
	std::size_t lo = 0, hi = a.size(); // invariant: if key is present, it is in [lo, hi)

	while (lo < hi) {
		std::size_t mid = lo + (hi - lo) / 2; // no overflow, unlike (lo + hi) / 2

		if (a[mid] == key)
			return mid;
		if (a[mid] < key)
			lo = mid + 1;
		else
			hi = mid;
	}
	return std::nullopt;
}
