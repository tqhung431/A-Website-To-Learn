#include <algorithm>
#include <random>
#include <string>
#include <vector>

#include "check.h"
#include "ediff.hpp"

// Reference: full (n+1) x (m+1) table.
static std::size_t ed_ref(const std::string &a, const std::string &b)
{
	std::vector<std::vector<std::size_t>> d(a.size() + 1, std::vector<std::size_t>(b.size() + 1));

	for (std::size_t i = 0; i <= a.size(); i++)
		for (std::size_t j = 0; j <= b.size(); j++)
			d[i][j] = !i || !j ? i + j
					   : std::min({ d[i - 1][j - 1] + (a[i - 1] != b[j - 1]),
							d[i - 1][j] + 1, d[i][j - 1] + 1 });
	return d[a.size()][b.size()];
}

static std::string rand_str(std::mt19937 &rng, std::size_t max)
{
	std::string s(rng() % (max + 1), ' ');

	for (char &c : s)
		c = "abcd"[rng() % 4]; // small alphabet: many partial matches
	return s;
}

TEST(edit_distance_known_pairs)
{
	CHECK_EQ(edit_distance("kitten", "sitting"), 3);
	CHECK_EQ(edit_distance("flaw", "lawn"), 2);
	CHECK_EQ(edit_distance("", "abc"), 3);
	CHECK_EQ(edit_distance("abc", ""), 3);
	CHECK_EQ(edit_distance("", ""), 0);
	CHECK_EQ(edit_distance("CONFIG_VFAT_FS", "CONFIG_VFAT_FS"), 0);
	CHECK_EQ(edit_distance("CONFIG_VFAT_FSS", "CONFIG_VFAT_FS"), 1);
	CHECK_EQ(edit_distance("CONFIG_SPI_BCM2385", "CONFIG_SPI_BCM2835"), 2); // a swap is two edits
}

TEST(edit_distance_matches_full_table)
{
	std::mt19937 rng(43);
	int bad = 0;

	for (int i = 0; i < 3000; i++) {
		std::string a = rand_str(rng, 32), b = rand_str(rng, 32);
		std::size_t d = edit_distance(a, b);

		if (d != ed_ref(a, b) || d != edit_distance(b, a)) // also symmetric
			bad++;
	}
	CHECK_EQ(bad, 0);
}

using Lines = std::vector<std::string>;

TEST(diff_small_example)
{
	Lines a = { "A", "B", "C" }, b = { "A", "C", "D" };
	std::vector<Edit> e = line_diff(a, b);

	CHECK_EQ(e.size(), 4);
	if (e.size() != 4)
		return;
	CHECK(e[0].op == ' ' && e[0].ai == 0 && e[0].bi == 0);
	CHECK(e[1].op == '-' && e[1].ai == 1);
	CHECK(e[2].op == ' ' && e[2].ai == 2 && e[2].bi == 1);
	CHECK(e[3].op == '+' && e[3].bi == 2);
}

TEST(diff_deletes_before_inserts)
{
	Lines a = { "x", "old", "y" }, b = { "x", "new", "y" };
	std::vector<Edit> e = line_diff(a, b);

	CHECK_EQ(e.size(), 4);
	CHECK(e.size() == 4 && e[1].op == '-' && e[2].op == '+');
	e = line_diff({}, b); // empty old file: all '+'
	CHECK_EQ(e.size(), 3);
	CHECK(e.size() == 3 && e[0].op == '+' && e[2].op == '+');
	e = line_diff(a, {});
	CHECK_EQ(e.size(), 3);
	CHECK(e.size() == 3 && e[0].op == '-');
}

static std::size_t lcs_ref(std::span<const std::string> a, std::span<const std::string> b)
{
	if (a.empty() || b.empty())
		return 0;
	if (a[0] == b[0])
		return 1 + lcs_ref(a.subspan(1), b.subspan(1));
	return std::max(lcs_ref(a.subspan(1), b), lcs_ref(a, b.subspan(1)));
}

// The edits must rebuild both files, and keep exactly an LCS worth of lines.
TEST(diff_is_valid_and_minimal)
{
	static const char *words[] = { "a", "b", "c" };
	std::mt19937 rng(47);
	int bad = 0;

	for (int round = 0; round < 2000; round++) {
		Lines a(rng() % 10), b(rng() % 10);
		std::size_t ia = 0, ib = 0, same = 0;

		for (std::string &s : a)
			s = words[rng() % 3];
		for (std::string &s : b)
			s = words[rng() % 3];
		for (const Edit &e : line_diff(a, b)) {
			if (e.op != '+' && (e.ai != ia++ || ia > a.size()))
				bad++;
			if (e.op != '-' && (e.bi != ib++ || ib > b.size()))
				bad++;
			if (e.op == ' ') {
				same++;
				if (e.ai < a.size() && e.bi < b.size() && a[e.ai] != b[e.bi])
					bad++;
			}
		}
		if (ia != a.size() || ib != b.size() || same != lcs_ref(a, b))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(suggest_kconfig_names)
{
	Lines dict = { "CONFIG_VFAT_FS", "CONFIG_USB_SERIAL", "CONFIG_SPI_BCM2835", "CONFIG_MSDOS_FS" };

	CHECK(suggest("CONFIG_VFAT_FSS", dict, 2) == 0u);
	CHECK(suggest("CONFIG_USB_SERAL", dict, 2) == 1u);
	CHECK(suggest("CONFIG_SPI_BCM2385", dict, 2) == 2u);
	CHECK(!suggest("CONFIG_MY_VENDOR_HACK", dict, 2));
}

int main()
{
	RUN(edit_distance_known_pairs);
	RUN(edit_distance_matches_full_table);
	RUN(diff_small_example);
	RUN(diff_deletes_before_inserts);
	RUN(diff_is_valid_and_minimal);
	RUN(suggest_kconfig_names);
	return check_summary();
}
