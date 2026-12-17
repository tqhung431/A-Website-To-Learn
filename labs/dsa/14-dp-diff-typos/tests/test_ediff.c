#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "ediff.h"

/* edit_distance with an exactly-sized heap row buffer (ASan checks bounds). */
static size_t ed(const char *a, const char *b)
{
	size_t *row = malloc(2 * (strlen(b) + 1) * sizeof(*row)), d;

	d = edit_distance(a, b, row);
	free(row);
	return d;
}

/* Reference: full (n+1) x (m+1) table, recursion-free. */
static size_t ed_ref(const char *a, const char *b)
{
	size_t la = strlen(a), lb = strlen(b), d[33][33];

	for (size_t i = 0; i <= la; i++)
		for (size_t j = 0; j <= lb; j++) {
			size_t best;

			if (!i || !j) {
				d[i][j] = i + j;
				continue;
			}
			best = d[i - 1][j - 1] + (a[i - 1] != b[j - 1]);
			if (d[i - 1][j] + 1 < best)
				best = d[i - 1][j] + 1;
			if (d[i][j - 1] + 1 < best)
				best = d[i][j - 1] + 1;
			d[i][j] = best;
		}
	return d[la][lb];
}

static void rand_str(char *s, size_t max)
{
	size_t n = (size_t)rand() % (max + 1);

	for (size_t i = 0; i < n; i++)
		s[i] = "abcd"[rand() % 4]; /* small alphabet: many partial matches */
	s[n] = '\0';
}

TEST(edit_distance_known_pairs)
{
	CHECK_EQ(ed("kitten", "sitting"), 3);
	CHECK_EQ(ed("flaw", "lawn"), 2);
	CHECK_EQ(ed("", "abc"), 3);
	CHECK_EQ(ed("abc", ""), 3);
	CHECK_EQ(ed("", ""), 0);
	CHECK_EQ(ed("CONFIG_VFAT_FS", "CONFIG_VFAT_FS"), 0);
	CHECK_EQ(ed("CONFIG_VFAT_FSS", "CONFIG_VFAT_FS"), 1);
	CHECK_EQ(ed("CONFIG_SPI_BCM2385", "CONFIG_SPI_BCM2835"), 2); /* a swap is two edits */
}

TEST(edit_distance_matches_full_table)
{
	char a[33], b[33];
	int bad = 0;

	srand(43);
	for (int i = 0; i < 3000; i++) {
		size_t d;

		rand_str(a, 32);
		rand_str(b, 32);
		d = ed(a, b);
		if (d != ed_ref(a, b) || d != ed(b, a)) /* also symmetric */
			bad++;
	}
	CHECK_EQ(bad, 0);
}

static size_t diff(const char *const *a, size_t na, const char *const *b, size_t nb,
		   struct edit *out)
{
	uint32_t *t = malloc((na + 1) * (nb + 1) * sizeof(*t));
	size_t k = line_diff(a, na, b, nb, t, out);

	free(t);
	return k;
}

TEST(diff_small_example)
{
	const char *a[] = { "A", "B", "C" }, *b[] = { "A", "C", "D" };
	struct edit e[6];
	size_t k = diff(a, 3, b, 3, e);

	CHECK_EQ(k, 4);
	if (k != 4)
		return;
	CHECK(e[0].op == ' ' && e[0].ai == 0 && e[0].bi == 0);
	CHECK(e[1].op == '-' && e[1].ai == 1);
	CHECK(e[2].op == ' ' && e[2].ai == 2 && e[2].bi == 1);
	CHECK(e[3].op == '+' && e[3].bi == 2);
}

TEST(diff_deletes_before_inserts)
{
	const char *a[] = { "x", "old", "y" }, *b[] = { "x", "new", "y" };
	struct edit e[6];
	size_t k = diff(a, 3, b, 3, e);

	CHECK_EQ(k, 4);
	CHECK(k == 4 && e[1].op == '-' && e[2].op == '+');
	CHECK_EQ(diff(a, 0, b, 3, e), 3); /* empty old file: all '+' */
	CHECK(e[0].op == '+' && e[2].op == '+');
	CHECK_EQ(diff(a, 3, b, 0, e), 3);
	CHECK(e[0].op == '-');
}

static size_t lcs_ref(const char *const *a, size_t na, const char *const *b, size_t nb)
{
	if (!na || !nb)
		return 0;
	if (!strcmp(a[0], b[0]))
		return 1 + lcs_ref(a + 1, na - 1, b + 1, nb - 1);
	size_t x = lcs_ref(a + 1, na - 1, b, nb), y = lcs_ref(a, na, b + 1, nb - 1);
	return x > y ? x : y;
}

/* The edits must rebuild both files, and keep exactly an LCS worth of lines. */
TEST(diff_is_valid_and_minimal)
{
	static const char *words[] = { "a", "b", "c" };
	const char *a[10], *b[10];
	struct edit e[20];
	int bad = 0;

	srand(47);
	for (int round = 0; round < 2000; round++) {
		size_t na = (size_t)rand() % 10, nb = (size_t)rand() % 10, k, ia = 0, ib = 0, same = 0;

		for (size_t i = 0; i < na; i++)
			a[i] = words[rand() % 3];
		for (size_t i = 0; i < nb; i++)
			b[i] = words[rand() % 3];
		k = diff(a, na, b, nb, e);
		for (size_t i = 0; i < k; i++) {
			if (e[i].op != '+' && (e[i].ai != ia++ || ia > na))
				bad++;
			if (e[i].op != '-' && (e[i].bi != ib++ || ib > nb))
				bad++;
			if (e[i].op == ' ') {
				same++;
				if (e[i].ai < na && e[i].bi < nb && strcmp(a[e[i].ai], b[e[i].bi]))
					bad++;
			}
		}
		if (ia != na || ib != nb || same != lcs_ref(a, na, b, nb))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(suggest_kconfig_names)
{
	const char *dict[] = { "CONFIG_VFAT_FS", "CONFIG_USB_SERIAL", "CONFIG_SPI_BCM2835", "CONFIG_MSDOS_FS" };
	size_t row[2 * 32];

	CHECK_EQ(suggest("CONFIG_VFAT_FSS", dict, 4, 2, row), 0);
	CHECK_EQ(suggest("CONFIG_USB_SERAL", dict, 4, 2, row), 1);
	CHECK_EQ(suggest("CONFIG_SPI_BCM2385", dict, 4, 2, row), 2);
	CHECK_EQ(suggest("CONFIG_MY_VENDOR_HACK", dict, 4, 2, row), -1);
}

int main(void)
{
	RUN(edit_distance_known_pairs);
	RUN(edit_distance_matches_full_table);
	RUN(diff_small_example);
	RUN(diff_deletes_before_inserts);
	RUN(diff_is_valid_and_minimal);
	RUN(suggest_kconfig_names);
	return check_summary();
}
