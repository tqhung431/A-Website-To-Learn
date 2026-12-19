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

// TODO (Lab 6.1). Element i is a[i]. Move elements with std::swap or std::move: never copy
// them (T may be move-only, e.g. std::unique_ptr).
//
// isort: for i = 1 .. n-1, swap element j = i leftwards while less(a[j], a[j - 1]), i.e.
//        while its left neighbour is STRICTLY greater. Stopping on equal keeps it stable.
//
// msort: bottom-up merge sort. For width w = 1, 2, 4, ... < n, merge every pair of runs
//        [lo, lo+w) and [lo+w, lo+2w) (clamped to n) from src into dst, then swap the roles
//        of src and dst (two spans: a and buf). On a tie take the element from the LEFT run.
//        At the end, move the result back into a if it is in buf.
//
// hsort: build a MAX-heap in place (sift down i = n/2-1 .. 0), then repeatedly swap the
//        root with the last element of the heap, shrink the heap by one and sift the root
//        down. Careful: i is std::size_t, so "for (i = n/2 - 1; i >= 0; i--)" never ends.

template <typename T, typename Less = std::less<>>
void isort(lab::span<T> a, Less less = {})
{
	(void)a;
	(void)less;
}

// buf must have at least a.size() elements.
template <typename T, typename Less = std::less<>>
void msort(lab::span<T> a, lab::span<T> buf, Less less = {})
{
	(void)a;
	(void)buf;
	(void)less;
}

template <typename T, typename Less = std::less<>>
void hsort(lab::span<T> a, Less less = {})
{
	(void)a;
	(void)less;
}

#endif
