#ifndef PARTITION_POINT_HPP
#define PARTITION_POINT_HPP

#include <cstddef>

// For a predicate that is true for i < k and false for i >= k (over 0 <= i < n), return k.
// Binary search with O(log n) calls to pred. Works for any n up to SIZE_MAX: the middle is
// computed without overflowing. (std::partition_point does the same on an iterator range.)
template <typename Pred>
std::size_t partition_point(std::size_t n, Pred pred)
{
	// TODO (Lab 6.2): keep lo = 0, hi = n with "pred is true below lo, false at/after hi".
	// While lo < hi: mid = lo + (hi - lo) / 2; if pred(mid) lo = mid + 1, else hi = mid.
	// Never write (lo + hi) / 2: the test uses n close to SIZE_MAX.
	(void)n;
	(void)pred;
	return 0;
}

#endif
