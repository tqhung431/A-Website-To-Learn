#include <string.h>

#include "ediff.h"

/*
 * TODO (Lab 7.2).
 *
 * edit_distance: D[i][j] for the first i chars of a and the first j chars of b.
 *   D[0][j] = j, D[i][0] = i,
 *   D[i][j] = min(D[i-1][j] + 1, D[i][j-1] + 1, D[i-1][j-1] + (a[i-1] != b[j-1])).
 *   Keep only two rows: prev = row, cur = row + strlen(b) + 1, swap after each i.
 *
 * line_diff: L(i, j) = LCS length of the SUFFIXES a[i..] and b[j..], stored at
 *   table[i * (nb + 1) + j]. L = 0 when i == na or j == nb; equal lines: L(i+1, j+1) + 1;
 *   else max(L(i+1, j), L(i, j+1)). Fill i and j from the end (careful: size_t loops).
 *   Then walk i = j = 0 forwards:
 *     a[i] == b[j]                          -> ' ', i++, j++
 *     j == nb, or (i < na and L(i+1,j) >= L(i,j+1)) -> '-', i++
 *     otherwise                             -> '+', j++
 */

size_t edit_distance(const char *a, const char *b, size_t *row)
{
	(void)a;
	(void)b;
	(void)row;
	return 0;
}

size_t line_diff(const char *const *a, size_t na, const char *const *b, size_t nb,
		 uint32_t *table, struct edit *out)
{
	(void)a;
	(void)na;
	(void)b;
	(void)nb;
	(void)table;
	(void)out;
	return 0;
}
