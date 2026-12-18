#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <random>

#include "check.h"
#include "region.hpp"

using S = InsertStatus;
static constexpr std::uint64_t max64 = std::numeric_limits<std::uint64_t>::max();

static Region R(std::uint64_t base, std::uint64_t size)
{
	Region r;

	r.base = base;
	r.size = size;
	return r;
}

// In-order walk: true if bases strictly increase and regions do not overlap.
static bool sorted_and_disjoint(const BstRoot &root, long &count)
{
	const Region *prev = nullptr;
	long n = 0;

	for (BstNode *p = bst_first(root); p && n < 100000; p = bst_next(*p), n++) {
		const Region *r = region_of(p);

		if (prev && r->base <= prev->last())
			return false;
		prev = r;
	}
	count = n;
	return true;
}

TEST(insert_and_find)
{
	BstRoot root;
	Region a = R(0x1000, 0x100), b = R(0x3000, 0x1000), c = R(0x2000, 0x10);

	CHECK(region_insert(root, a) == S::ok);
	CHECK(region_insert(root, b) == S::ok);
	CHECK(region_insert(root, c) == S::ok);
	CHECK(region_find(root, 0x1000) == &a);    // first byte
	CHECK(region_find(root, 0x10ff) == &a);    // last byte
	CHECK(region_find(root, 0x1100) == nullptr); // one past the end
	CHECK(region_find(root, 0x200f) == &c);
	CHECK(region_find(root, 0x3800) == &b);
	CHECK(region_find(root, 0x0) == nullptr);
	CHECK(region_find(root, max64) == nullptr);
	CHECK_EQ(bst_check_links(root), 3);
}

TEST(rejects_overlaps_and_bad_sizes)
{
	BstRoot root;
	Region a = R(0x1000, 0x1000); // [0x1000, 0x1fff]
	Region same = R(0x1000, 0x1000), left = R(0x0800, 0x0900), right = R(0x1fff, 0x10);
	Region last_byte = R(0x0f00, 0x101); // [0x0f00, 0x1000]: shares one byte
	Region inside = R(0x1400, 0x10), around = R(0x0, 0x10000);
	Region before = R(0x0, 0x1000), after = R(0x2000, 0x1000); // touching: fine
	Region empty = R(0x9000, 0), wraps = R(max64 - 0xfff, 0x2000);
	Region top = R(max64 - 0xfff, 0x1000); // ends exactly at 2^64
	Region *clash = nullptr;

	CHECK(region_insert(root, a) == S::ok);
	CHECK(region_insert(root, same, &clash) == S::overlap);
	CHECK(clash == &a);
	CHECK(region_insert(root, left) == S::overlap);
	CHECK(region_insert(root, right) == S::overlap);
	CHECK(region_insert(root, last_byte) == S::overlap);
	CHECK(region_insert(root, inside) == S::overlap);
	CHECK(region_insert(root, around) == S::overlap);
	CHECK(region_insert(root, before) == S::ok);
	CHECK(region_insert(root, after) == S::ok);
	CHECK(region_insert(root, empty) == S::invalid);
	CHECK(region_insert(root, wraps) == S::invalid);
	CHECK(region_insert(root, top) == S::ok);
	CHECK(region_find(root, max64) == &top);
	CHECK_EQ(bst_check_links(root), 4);
}

TEST(in_order_iteration)
{
	BstRoot root;
	static std::array<Region, 100> r;
	std::mt19937 rng(3);
	long n = -1;

	for (std::size_t i = 0; i < r.size(); i++) // bases 0x0, 0x100, ...
		r[i] = R(i * 0x100, 0x80);
	std::shuffle(r.begin(), r.end(), rng); // inserted in shuffled order
	for (Region &x : r)
		region_insert(root, x);
	CHECK(bst_first(root) != nullptr && region_of(bst_first(root))->base == 0);
	CHECK(sorted_and_disjoint(root, n));
	CHECK_EQ(n, 100);
}

// Tree built from bases 50, 30, 70, 20, 40, 60, 80, 65 (x 0x100):
//
//              50
//          30       70
//        20  40   60   80
//                   65
TEST(erase_all_cases)
{
	static const int order[] = { 50, 30, 70, 20, 40, 60, 80, 65 };
	BstRoot root;
	std::array<Region, 8> r;
	long n = -1;

	for (int i = 0; i < 8; i++) {
		r[i] = R((std::uint64_t)order[i] * 0x100, 0x10);
		region_insert(root, r[i]);
	}
	if (bst_check_links(root) != 8 || bst_first(root) == nullptr) {
		CHECK(!"insert and bst_first must work first");
		return;
	}
	// After each erase, stop at the first broken link: walking a broken tree can loop.
	region_erase(root, r[3]); // 20: leaf
	CHECK(r[3].node.parent == nullptr && r[3].node.left == nullptr && r[3].node.right == nullptr);
	CHECK_EQ(bst_check_links(root), 7);
	if (bst_check_links(root) != 7)
		return;
	region_erase(root, r[5]); // 60: only a right child (65)
	CHECK_EQ(bst_check_links(root), 6);
	CHECK(r[2].node.left == &r[7].node);
	if (bst_check_links(root) != 6)
		return;
	region_erase(root, r[2]); // 70: two children, successor 80 is its direct child
	CHECK_EQ(bst_check_links(root), 5);
	if (bst_check_links(root) != 5)
		return;
	region_erase(root, r[0]); // 50: the root, two children, successor 65 is deeper
	CHECK_EQ(bst_check_links(root), 4);
	if (bst_check_links(root) != 4)
		return;
	CHECK(root.node == &r[7].node); // 65 moved up: the node, not a copy of its key
	CHECK(sorted_and_disjoint(root, n));
	CHECK_EQ(n, 4);
	CHECK(region_find(root, 50 * 0x100) == nullptr);
	CHECK(region_find(root, 65 * 0x100) == &r[7]);
	CHECK(region_find(root, 80 * 0x100) == &r[6]);
	for (Region &x : r)
		if (x.node.parent || x.node.left || x.node.right || root.node == &x.node)
			region_erase(root, x); // still linked: erase the rest
	CHECK(root.node == nullptr);
}

// Random insert / erase / find in a small address space, against a plain array.
TEST(matches_reference_model)
{
	constexpr int n_regions = 128, space = 1 << 16;
	static std::array<Region, n_regions> r;
	static std::array<bool, n_regions> in;
	BstRoot root;
	std::mt19937 rng(5);
	int mismatches = 0, bad = 0;

	for (int op = 0; op < 60000 && mismatches < 5 && !bad; op++) {
		std::size_t i = rng() % n_regions;
		unsigned k = rng() % 3;

		if (k == 0 && !in[i]) {
			S want = S::ok;

			r[i].base = rng() % space;
			r[i].size = 1 + rng() % 512;
			for (std::size_t j = 0; j < n_regions; j++)
				if (in[j] && r[i].base <= r[j].last() && r[j].base <= r[i].last())
					want = S::overlap;
			S e = region_insert(root, r[i]);
			if (e != want)
				mismatches++;
			if (e == S::ok)
				in[i] = true;
		} else if (k == 1 && in[i]) {
			region_erase(root, r[i]);
			in[i] = false;
		} else {
			std::uint64_t addr = rng() % space;
			Region *want = nullptr;

			for (std::size_t j = 0; j < n_regions; j++)
				if (in[j] && addr >= r[j].base && addr <= r[j].last())
					want = &r[j];
			if (region_find(root, addr) != want)
				mismatches++;
		}
		if (k == 1 || op % 64 == 0) { // after every erase
			long n = -1, cnt = std::count(in.begin(), in.end(), true);

			if (bst_check_links(root) != cnt || !sorted_and_disjoint(root, n) || n != cnt)
				bad++;
		}
	}
	CHECK_EQ(mismatches, 0);
	CHECK_EQ(bad, 0);
}

// A plain BST has no balancing: sorted input makes it a linked list.
TEST(sorted_input_degenerates)
{
	static std::array<Region, 512> asc, rnd;
	BstRoot ra, rr;
	std::mt19937 rng(9);

	for (std::uint64_t i = 0; i < 512; i++) {
		asc[i] = R(i << 12, 0x1000);
		region_insert(ra, asc[i]);
		rnd[i] = R(((std::uint64_t)(rng() & 0x7fffffff) << 12) | (i << 44), 0x1000);
	}
	std::shuffle(rnd.begin(), rnd.end(), rng);
	for (Region &x : rnd)
		region_insert(rr, x);
	std::size_t ha = bst_height(ra), hr = bst_height(rr);
	CHECK_EQ(ha, 512);
	CHECK(hr >= 10 && hr < 40); // about 2-3x log2(512) = 18-27 for random order
}

int main()
{
	RUN(insert_and_find);
	RUN(rejects_overlaps_and_bad_sizes);
	RUN(in_order_iteration);
	RUN(erase_all_cases);
	RUN(matches_reference_model);
	RUN(sorted_input_degenerates);
	return check_summary();
}
