// Three sorts on a lab::span<T>, ordered by `less(a, b)` ("a goes before b"), like std::sort.
//
//   isort  insertion sort   stable    in place   O(n^2), very fast for small or nearly sorted n
//   msort  merge sort       stable    needs a buffer of n elements   O(n log n) always
//   hsort  heapsort         UNSTABLE  in place, no recursion   O(n log n) always
//
// The kernel's sort() (lib/sort.c) is a heapsort for exactly the reasons in the last row;
// list_sort() (lib/list_sort.c) is a merge sort, because it must be stable. In the C++
// library, std::stable_sort is a merge sort and std::sort an introsort (quicksort that
// falls back to heapsort).
//
// Elements are moved (std::move, std::swap), never copied: T may be a move-only type.
#ifndef SORTS_HPP
#define SORTS_HPP

#include <algorithm>
#include <cstddef>
#include <functional>
#include "span.hpp"
#include <utility>

template <typename T, typename Less = std::less<>>
void isort(lab::span<T> a, Less less = {})
{
	for (std::size_t i = 1; i < a.size(); i++)
		// Swap the new element left while its left neighbour is STRICTLY greater: equal
		// elements never pass each other, so the sort is stable.
		for (std::size_t j = i; j > 0 && less(a[j], a[j - 1]); j--)
			std::swap(a[j - 1], a[j]);
}

// Merge the sorted runs [lo, mid) and [mid, hi) of src into dst.
template <typename T, typename Less>
void merge_runs(lab::span<T> src, lab::span<T> dst, std::size_t lo, std::size_t mid, std::size_t hi,
		Less &less)
{
	std::size_t i = lo, j = mid, k = lo;

	while (i < mid && j < hi) {
		// Take from the RIGHT run only if it is strictly smaller: ties go left, which is
		// what makes the sort stable.
		if (less(src[j], src[i]))
			dst[k++] = std::move(src[j++]);
		else
			dst[k++] = std::move(src[i++]);
	}
	while (i < mid)
		dst[k++] = std::move(src[i++]);
	while (j < hi)
		dst[k++] = std::move(src[j++]);
}

// buf must have at least a.size() elements.
template <typename T, typename Less = std::less<>>
void msort(lab::span<T> a, lab::span<T> buf, Less less = {})
{
	std::size_t n = a.size();
	lab::span<T> src = a, dst = buf.first(n);

	// Bottom-up: merge runs of width 1, 2, 4, ... alternating between the two arrays.
	// No recursion, so stack use is constant.
	for (std::size_t w = 1; w < n; w *= 2) {
		for (std::size_t lo = 0; lo < n; lo += 2 * w)
			merge_runs(src, dst, lo, std::min(lo + w, n), std::min(lo + 2 * w, n), less);
		std::swap(src, dst);
	}
	if (src.data() != a.data())
		std::move(src.begin(), src.end(), a.begin());
}

template <typename T, typename Less>
void heap_sift_down(lab::span<T> a, std::size_t i, std::size_t n, Less &less)
{
	for (;;) {
		std::size_t c = 2 * i + 1;

		if (c >= n)
			return;
		if (c + 1 < n && less(a[c], a[c + 1]))
			c++; // the larger child: this is a MAX-heap
		if (!less(a[i], a[c]))
			return;
		std::swap(a[i], a[c]);
		i = c;
	}
}

template <typename T, typename Less = std::less<>>
void hsort(lab::span<T> a, Less less = {})
{
	std::size_t n = a.size();

	if (n < 2)
		return;
	// Build a max-heap bottom-up in O(n): sift down every parent, last one first.
	for (std::size_t i = n / 2; i-- > 0;)
		heap_sift_down(a, i, n, less);
	// Move the maximum to the end, shrink the heap, repair the root.
	for (std::size_t end = n - 1; end > 0; end--) {
		std::swap(a[0], a[end]);
		heap_sift_down(a, 0, end, less);
	}
}

#endif
