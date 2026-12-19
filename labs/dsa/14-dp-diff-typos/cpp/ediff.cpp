#include <algorithm>
#include <cstdint>

#include "ediff.hpp"

// TODO (Lab 7.2).
//
// edit_distance: D[i][j] for the first i chars of a and the first j chars of b.
//   D[0][j] = j, D[i][0] = i,
//   D[i][j] = min(D[i-1][j] + 1, D[i][j-1] + 1, D[i-1][j-1] + (a[i-1] != b[j-1])).
//   Keep only two rows: std::vector prev, cur of b.size() + 1; std::swap them after each i.
//
// line_diff: L(i, j) = LCS length of the SUFFIXES a[i..] and b[j..], in a
//   std::vector<std::uint32_t> of (na + 1) * (nb + 1) at [i * (nb + 1) + j].
//   L = 0 when i == na or j == nb; equal lines: L(i+1, j+1) + 1;
//   else max(L(i+1, j), L(i, j+1)). Fill i and j from the end (careful: size_t loops).
//   Then walk i = j = 0 forwards:
//     a[i] == b[j]                                   -> ' ', i++, j++
//     j == nb, or (i < na and L(i+1,j) >= L(i,j+1))  -> '-', i++
//     otherwise                                      -> '+', j++

std::size_t edit_distance(std::string_view a, std::string_view b)
{
	(void)a;
	(void)b;
	return 0;
}

std::vector<Edit> line_diff(lab::span<const std::string> a, lab::span<const std::string> b)
{
	(void)a;
	(void)b;
	return {};
}
