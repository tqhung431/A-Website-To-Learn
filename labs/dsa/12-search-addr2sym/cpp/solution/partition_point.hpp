#ifndef PARTITION_POINT_HPP
#define PARTITION_POINT_HPP

#include <cstddef>

// For a predicate that is true for i < k and false for i >= k (over 0 <= i < n), return k.
// Binary search with O(log n) calls to pred. Works for any n up to SIZE_MAX: the middle is
// computed without overflowing. (std::partition_point does the same on an iterator range.)
template <typename Pred>
std::size_t partition_point(std::size_t n, Pred pred)
{
	std::size_t lo = 0, hi = n; // invariant: pred true below lo, false at and above hi

	while (lo < hi) {
		std::size_t mid = lo + (hi - lo) / 2; // (lo + hi) / 2 overflows for large n

		if (pred(mid))
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo;
}

#endif
