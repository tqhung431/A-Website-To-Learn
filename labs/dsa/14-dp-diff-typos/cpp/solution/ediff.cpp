#include <algorithm>
#include <cstdint>

#include "ediff.hpp"

std::size_t edit_distance(std::string_view a, std::string_view b)
{
	std::vector<std::size_t> prev(b.size() + 1), cur(b.size() + 1);

	// D[i][j] = distance between the first i chars of a and the first j chars of b.
	// Row 0: turning "" into b[0..j) takes j insertions.
	for (std::size_t j = 0; j <= b.size(); j++)
		prev[j] = j;
	for (std::size_t i = 1; i <= a.size(); i++) {
		cur[0] = i; // i deletions
		for (std::size_t j = 1; j <= b.size(); j++)
			cur[j] = std::min({ prev[j] + 1,                                  // delete a[i-1]
					    cur[j - 1] + 1,                               // insert b[j-1]
					    prev[j - 1] + (a[i - 1] != b[j - 1] ? 1u : 0u) }); // keep or substitute
		std::swap(prev, cur); // swaps the buffers, no copy
	}
	return prev[b.size()];
}

std::vector<Edit> line_diff(lab::span<const std::string> a, lab::span<const std::string> b)
{
	const std::size_t na = a.size(), nb = b.size();
	std::vector<std::uint32_t> table((na + 1) * (nb + 1), 0);
	auto L = [&](std::size_t i, std::size_t j) -> std::uint32_t & { return table[i * (nb + 1) + j]; };
	std::vector<Edit> out;
	std::size_t i, j;

	// L(i, j) = length of the LCS of a[i..] and b[j..] (suffixes), filled backwards so
	// the diff can then be written forwards. Row na and column nb stay 0.
	for (i = na; i-- > 0;)
		for (j = nb; j-- > 0;)
			L(i, j) = a[i] == b[j] ? L(i + 1, j + 1) + 1 : std::max(L(i + 1, j), L(i, j + 1));

	out.reserve(na + nb);
	i = j = 0;
	while (i < na || j < nb) {
		if (i < na && j < nb && a[i] == b[j])
			out.push_back({ ' ', i++, j++ });
		else if (j == nb || (i < na && L(i + 1, j) >= L(i, j + 1)))
			out.push_back({ '-', i++, j }); // dropping a[i] loses nothing
		else
			out.push_back({ '+', i, j++ });
	}
	return out;
}
