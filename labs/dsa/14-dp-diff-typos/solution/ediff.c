#include <string.h>

#include "ediff.h"

static size_t min3(size_t a, size_t b, size_t c)
{
	size_t m = a < b ? a : b;

	return m < c ? m : c;
}

size_t edit_distance(const char *a, const char *b, size_t *row)
{
	size_t la = strlen(a), lb = strlen(b);
	size_t *prev = row, *cur = row + lb + 1, *t;

	/* D[i][j] = distance between the first i chars of a and the first j chars of b.
	 * Row 0: turning "" into b[0..j) takes j insertions. */
	for (size_t j = 0; j <= lb; j++)
		prev[j] = j;
	for (size_t i = 1; i <= la; i++) {
		cur[0] = i; /* i deletions */
		for (size_t j = 1; j <= lb; j++)
			cur[j] = min3(prev[j] + 1,                          /* delete a[i-1] */
				      cur[j - 1] + 1,                       /* insert b[j-1] */
				      prev[j - 1] + (a[i - 1] != b[j - 1])); /* keep or substitute */
		t = prev;
		prev = cur;
		cur = t;
	}
	return prev[lb];
}

size_t line_diff(const char *const *a, size_t na, const char *const *b, size_t nb,
		 uint32_t *table, struct edit *out)
{
#define L(i, j) table[(i) * (nb + 1) + (j)]
	size_t i, j, k = 0;

	/* L(i, j) = length of the LCS of a[i..] and b[j..] (suffixes), filled backwards so
	 * the diff can then be written forwards. */
	for (i = na + 1; i-- > 0;)
		for (j = nb + 1; j-- > 0;) {
			if (i == na || j == nb)
				L(i, j) = 0;
			else if (strcmp(a[i], b[j]) == 0)
				L(i, j) = L(i + 1, j + 1) + 1;
			else
				L(i, j) = L(i + 1, j) > L(i, j + 1) ? L(i + 1, j) : L(i, j + 1);
		}
	i = j = 0;
	while (i < na || j < nb) {
		if (i < na && j < nb && strcmp(a[i], b[j]) == 0) {
			out[k++] = (struct edit){ ' ', i++, j++ };
		} else if (j == nb || (i < na && L(i + 1, j) >= L(i, j + 1))) {
			out[k++] = (struct edit){ '-', i++, j }; /* dropping a[i] loses nothing */
		} else {
			out[k++] = (struct edit){ '+', i, j++ };
		}
	}
	return k;
#undef L
}
