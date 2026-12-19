// Two classic dynamic-programming tables over strings:
//   - edit (Levenshtein) distance, for "did you mean CONFIG_VFAT_FS?" suggestions
//   - longest common subsequence of lines, for a minimal line diff
#ifndef EDIFF_HPP
#define EDIFF_HPP

#include <cstddef>
#include <optional>
#include "span.hpp"
#include <string>
#include <string_view>
#include <vector>

// Lab 7.2 (ediff.cpp). Minimum number of single-character insertions, deletions and
// substitutions turning a into b. Keep only two rows of the table: O(|b|) memory.
std::size_t edit_distance(std::string_view a, std::string_view b);

struct Edit {
	char op;            // ' ' same line, '-' only in a, '+' only in b
	std::size_t ai, bi; // index into a (for ' ' and '-') and into b (for ' ' and '+')
};

// Lab 7.2 (ediff.cpp). Line diff from the LCS table: at most a.size() + b.size() edits.
// On a tie, a deletion comes before an insertion (like diff -u).
std::vector<Edit> line_diff(lab::span<const std::string> a, lab::span<const std::string> b);

// Given (ediff_common.cpp): index of the word in dict closest to `word` with
// distance <= maxdist (first one on ties), or nullopt.
std::optional<std::size_t> suggest(std::string_view word, lab::span<const std::string> dict,
				   std::size_t maxdist);

#endif
