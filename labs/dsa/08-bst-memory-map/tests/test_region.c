#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "check.h"
#include "region.h"

#define R(b, s) { .base = (b), .size = (s), .name = #b }

/* In-order walk: 1 if bases strictly increase and regions do not overlap. */
static int sorted_and_disjoint(const struct bst_root *root, long *count)
{
	const struct region *prev = NULL;
	long n = 0;

	for (struct bst_node *p = bst_first(root); p && n < 100000; p = bst_next(p), n++) {
		const struct region *r = bst_entry(p, struct region, node);

		if (prev && r->base <= region_last(prev))
			return 0;
		prev = r;
	}
	*count = n;
	return 1;
}

TEST(insert_and_find)
{
	struct bst_root root = BST_ROOT_INIT;
	struct region a = R(0x1000, 0x100), b = R(0x3000, 0x1000), c = R(0x2000, 0x10);

	CHECK_EQ(region_insert(&root, &a, NULL), 0);
	CHECK_EQ(region_insert(&root, &b, NULL), 0);
	CHECK_EQ(region_insert(&root, &c, NULL), 0);
	CHECK(region_find(&root, 0x1000) == &a);  /* first byte */
	CHECK(region_find(&root, 0x10ff) == &a);  /* last byte */
	CHECK(region_find(&root, 0x1100) == NULL); /* one past the end */
	CHECK(region_find(&root, 0x200f) == &c);
	CHECK(region_find(&root, 0x3800) == &b);
	CHECK(region_find(&root, 0x0) == NULL);
	CHECK(region_find(&root, UINT64_MAX) == NULL);
	CHECK_EQ(bst_check_links(&root), 3);
}

TEST(rejects_overlaps_and_bad_sizes)
{
	struct bst_root root = BST_ROOT_INIT;
	struct region a = R(0x1000, 0x1000); /* [0x1000, 0x1fff] */
	struct region same = R(0x1000, 0x1000), left = R(0x0800, 0x0900), right = R(0x1fff, 0x10);
	struct region last_byte = R(0x0f00, 0x101); /* [0x0f00, 0x1000]: shares one byte */
	struct region inside = R(0x1400, 0x10), around = R(0x0, 0x10000);
	struct region before = R(0x0, 0x1000), after = R(0x2000, 0x1000); /* touching: fine */
	struct region empty = R(0x9000, 0), wraps = R(UINT64_MAX - 0xfff, 0x2000);
	struct region top = R(UINT64_MAX - 0xfff, 0x1000); /* ends exactly at 2^64 */
	struct region *clash = NULL;

	CHECK_EQ(region_insert(&root, &a, NULL), 0);
	CHECK_EQ(region_insert(&root, &same, &clash), -EEXIST);
	CHECK(clash == &a);
	CHECK_EQ(region_insert(&root, &left, NULL), -EEXIST);
	CHECK_EQ(region_insert(&root, &right, NULL), -EEXIST);
	CHECK_EQ(region_insert(&root, &last_byte, NULL), -EEXIST);
	CHECK_EQ(region_insert(&root, &inside, NULL), -EEXIST);
	CHECK_EQ(region_insert(&root, &around, NULL), -EEXIST);
	CHECK_EQ(region_insert(&root, &before, NULL), 0);
	CHECK_EQ(region_insert(&root, &after, NULL), 0);
	CHECK_EQ(region_insert(&root, &empty, NULL), -EINVAL);
	CHECK_EQ(region_insert(&root, &wraps, NULL), -EINVAL);
	CHECK_EQ(region_insert(&root, &top, NULL), 0);
	CHECK(region_find(&root, UINT64_MAX) == &top);
	CHECK_EQ(bst_check_links(&root), 4);
}

TEST(in_order_iteration)
{
	struct bst_root root = BST_ROOT_INIT;
	static struct region r[100];
	long n = -1;

	srand(3);
	for (int i = 0; i < 100; i++) { /* bases 0x0, 0x100, ... inserted in shuffled order */
		int j = rand() % (i + 1);

		r[i] = r[j];
		r[j] = (struct region){ .base = (uint64_t)i * 0x100, .size = 0x80 };
	}
	for (int i = 0; i < 100; i++)
		region_insert(&root, &r[i], NULL);
	CHECK(bst_first(&root) != NULL && bst_entry(bst_first(&root), struct region, node)->base == 0);
	CHECK(sorted_and_disjoint(&root, &n));
	CHECK_EQ(n, 100);
}

/*
 * Tree built from bases 50, 30, 70, 20, 40, 60, 80, 65 (x 0x100):
 *
 *              50
 *          30       70
 *        20  40   60   80
 *                   65
 */
TEST(erase_all_cases)
{
	static const int order[] = { 50, 30, 70, 20, 40, 60, 80, 65 };
	struct bst_root root = BST_ROOT_INIT;
	struct region r[8];
	long n = -1;

	for (int i = 0; i < 8; i++) {
		r[i] = (struct region){ .base = (uint64_t)order[i] * 0x100, .size = 0x10 };
		region_insert(&root, &r[i], NULL);
	}
	if (bst_check_links(&root) != 8 || bst_first(&root) == NULL) {
		CHECK(!"insert and bst_first must work first");
		return;
	}
	/* After each erase, stop at the first broken link: walking a broken tree can loop. */
	region_erase(&root, &r[3]); /* 20: leaf */
	CHECK(r[3].node.parent == NULL && r[3].node.left == NULL && r[3].node.right == NULL);
	CHECK_EQ(bst_check_links(&root), 7);
	if (bst_check_links(&root) != 7)
		return;
	region_erase(&root, &r[5]); /* 60: only a right child (65) */
	CHECK_EQ(bst_check_links(&root), 6);
	CHECK(r[2].node.left == &r[7].node);
	if (bst_check_links(&root) != 6)
		return;
	region_erase(&root, &r[2]); /* 70: two children, successor 80 is its direct child */
	CHECK_EQ(bst_check_links(&root), 5);
	if (bst_check_links(&root) != 5)
		return;
	region_erase(&root, &r[0]); /* 50: the root, two children, successor 65 is deeper */
	CHECK_EQ(bst_check_links(&root), 4);
	if (bst_check_links(&root) != 4)
		return;
	CHECK(root.node == &r[7].node); /* 65 moved up: the node, not a copy of its key */
	CHECK(sorted_and_disjoint(&root, &n));
	CHECK_EQ(n, 4);
	CHECK(region_find(&root, 50 * 0x100) == NULL);
	CHECK(region_find(&root, 65 * 0x100) == &r[7]);
	CHECK(region_find(&root, 80 * 0x100) == &r[6]);
	for (int i = 0; i < 8; i++)
		if (r[i].node.parent || r[i].node.left || r[i].node.right || root.node == &r[i].node)
			region_erase(&root, &r[i]); /* still linked: erase the rest */
	CHECK(root.node == NULL);
}

/* Random insert / erase / find in a small address space, against a plain array. */
TEST(matches_reference_model)
{
	enum { N = 128, SPACE = 1 << 16 };
	static struct region r[N];
	static int in[N];
	struct bst_root root = BST_ROOT_INIT;
	int mismatches = 0, bad = 0;

	srand(5);
	for (int op = 0; op < 60000 && mismatches < 5 && !bad; op++) {
		int i = rand() % N, k = rand() % 3;

		if (k == 0 && !in[i]) {
			int want = 0, e;

			r[i].base = (uint64_t)(rand() % SPACE);
			r[i].size = (uint64_t)(1 + rand() % 512);
			for (int j = 0; j < N; j++)
				if (in[j] && r[i].base <= region_last(&r[j]) && r[j].base <= region_last(&r[i]))
					want = -EEXIST;
			e = region_insert(&root, &r[i], NULL);
			if (e != want)
				mismatches++;
			if (e == 0)
				in[i] = 1;
		} else if (k == 1 && in[i]) {
			region_erase(&root, &r[i]);
			in[i] = 0;
		} else {
			uint64_t addr = (uint64_t)(rand() % SPACE);
			struct region *want = NULL;

			for (int j = 0; j < N; j++)
				if (in[j] && addr >= r[j].base && addr <= region_last(&r[j]))
					want = &r[j];
			if (region_find(&root, addr) != want)
				mismatches++;
		}
		if (k == 1 || op % 64 == 0) { /* after every erase */
			long n = -1, cnt = 0;

			for (int j = 0; j < N; j++)
				cnt += in[j];
			if (bst_check_links(&root) != cnt || !sorted_and_disjoint(&root, &n) || n != cnt)
				bad++;
		}
	}
	CHECK_EQ(mismatches, 0);
	CHECK_EQ(bad, 0);
}

/* A plain BST has no balancing: sorted input makes it a linked list. */
TEST(sorted_input_degenerates)
{
	static struct region asc[512], rnd[512];
	struct bst_root ra = BST_ROOT_INIT, rr = BST_ROOT_INIT;
	size_t ha, hr;

	srand(9);
	for (int i = 0; i < 512; i++) {
		asc[i] = (struct region){ .base = (uint64_t)i << 12, .size = 0x1000 };
		region_insert(&ra, &asc[i], NULL);
		rnd[i] = (struct region){ .base = ((uint64_t)rand() << 12) | ((uint64_t)i << 44), .size = 0x1000 };
	}
	for (int i = 511; i > 0; i--) { /* shuffle, then insert */
		int j = rand() % (i + 1);
		struct region t = rnd[i];

		rnd[i] = rnd[j];
		rnd[j] = t;
	}
	for (int i = 0; i < 512; i++)
		region_insert(&rr, &rnd[i], NULL);
	ha = bst_height(&ra);
	hr = bst_height(&rr);
	CHECK_EQ(ha, 512);
	CHECK(hr >= 10 && hr < 40); /* about 2-3x log2(512) = 18-27 for random order */
}

int main(void)
{
	RUN(insert_and_find);
	RUN(rejects_overlaps_and_bad_sizes);
	RUN(in_order_iteration);
	RUN(erase_all_cases);
	RUN(matches_reference_model);
	RUN(sorted_input_degenerates);
	return check_summary();
}
