/*
 * Two classic dynamic-programming tables over strings:
 *   - edit (Levenshtein) distance, for "did you mean CONFIG_VFAT_FS?" suggestions
 *   - longest common subsequence of lines, for a minimal line diff
 */
#ifndef EDIFF_H
#define EDIFF_H

#include <stddef.h>
#include <stdint.h>

/*
 * Lab 7.2 (ediff.c). Minimum number of single-character insertions, deletions and
 * substitutions turning a into b. `row` is caller scratch of 2 * (strlen(b) + 1)
 * entries: only two rows of the table are kept.
 */
size_t edit_distance(const char *a, const char *b, size_t *row);

struct edit {
	char op;       /* ' ' same line, '-' only in a, '+' only in b */
	size_t ai, bi; /* index into a (for ' ' and '-') and into b (for ' ' and '+') */
};

/*
 * Lab 7.2 (ediff.c). Line diff from the LCS table. `table` is caller scratch of
 * (na + 1) * (nb + 1) entries; `out` has room for na + nb edits. Lines are compared
 * with strcmp. On a tie, a deletion comes before an insertion (like diff -u).
 * Returns the number of edits written.
 */
size_t line_diff(const char *const *a, size_t na, const char *const *b, size_t nb,
		 uint32_t *table, struct edit *out);

/* Given (ediff_common.c): index of the word in dict[0..n) closest to `word` with
 * distance <= maxdist (first one on ties), or -1. `row` as for edit_distance, sized
 * for the longest dict word. */
long suggest(const char *word, const char *const *dict, size_t n, size_t maxdist, size_t *row);

#endif
