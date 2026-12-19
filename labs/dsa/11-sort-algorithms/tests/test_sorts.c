#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#define SORTS_USE_QSORT /* the reference */
#include "sorts.h"

static unsigned long ncmp;

static int cmp_u32(const void *a, const void *b)
{
	uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;

	ncmp++;
	return (x > y) - (x < y); /* never "return x - y": it overflows */
}

/* 3-byte elements: catches code that secretly assumes sizeof(int). */
static int cmp_3(const void *a, const void *b)
{
	ncmp++;
	return memcmp(a, b, 3);
}

struct rec {
	uint8_t key;  /* only 10 distinct keys: lots of ties */
	uint32_t seq; /* original position */
};

static int cmp_rec(const void *a, const void *b)
{
	const struct rec *x = a, *y = b;

	ncmp++;
	return (int)x->key - (int)y->key; /* safe: both fit easily in int */
}

typedef void (*sorter)(void *, size_t, size_t, cmp_fn);

static void *msort_buf;
static void msort_wrap(void *b, size_t n, size_t s, cmp_fn c)
{
	msort(b, n, s, c, msort_buf);
}

static int is_sorted_u32(const uint32_t *a, size_t n)
{
	for (size_t i = 1; i < n; i++)
		if (a[i - 1] > a[i])
			return 0;
	return 1;
}

/* Sort a copy with each pattern and compare against qsort. */
static int check_patterns(sorter sort, size_t maxn)
{
	static const size_t sizes[] = { 0, 1, 2, 3, 7, 64, 1000, 4097 };
	int bad = 0;

	for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
		size_t n = sizes[s];

		if (n > maxn)
			continue;
		for (int pat = 0; pat < 5; pat++) {
			uint32_t *a = malloc(n * 4 + 4), *want = malloc(n * 4 + 4);

			msort_buf = malloc(n * 4 + 1); /* exact size (+1 for n = 0): ASan checks bounds */
			for (size_t i = 0; i < n; i++)
				a[i] = pat == 0 ? (uint32_t)rand() :           /* random */
				       pat == 1 ? (uint32_t)i :                /* sorted */
				       pat == 2 ? (uint32_t)(n - i) :          /* reversed */
				       pat == 3 ? 42u :                        /* all equal */
				       (uint32_t)(i < n / 2 ? i : n - i);      /* organ pipe */
			memcpy(want, a, n * 4);
			qsort(want, n, 4, cmp_u32);
			sort(a, n, 4, cmp_u32);
			if (memcmp(a, want, n * 4) != 0)
				bad++;
			free(a);
			free(want);
			free(msort_buf);
		}
	}
	return bad;
}

static int stable(sorter sort)
{
	struct rec r[2000];

	msort_buf = malloc(sizeof(r));
	for (uint32_t i = 0; i < 2000; i++)
		r[i] = (struct rec){ .key = (uint8_t)(rand() % 10), .seq = i };
	sort(r, 2000, sizeof(r[0]), cmp_rec);
	free(msort_buf);
	for (int i = 1; i < 2000; i++)
		if (r[i - 1].key > r[i].key || (r[i - 1].key == r[i].key && r[i - 1].seq > r[i].seq))
			return 0;
	return 1;
}

static int odd_size(sorter sort)
{
	unsigned char a[300 * 3], want[300 * 3];

	msort_buf = malloc(sizeof(a));
	for (size_t i = 0; i < sizeof(a); i++)
		a[i] = (unsigned char)rand();
	memcpy(want, a, sizeof(a));
	qsort(want, 300, 3, cmp_3);
	sort(a, 300, 3, cmp_3);
	free(msort_buf);
	return memcmp(a, want, sizeof(a)) == 0;
}

TEST(insertion_sort)
{
	uint32_t a[1000];

	CHECK_EQ(check_patterns(isort, 1000), 0);
	CHECK(stable(isort));
	CHECK(odd_size(isort));
	for (uint32_t i = 0; i < 1000; i++)
		a[i] = i;
	ncmp = 0;
	isort(a, 1000, 4, cmp_u32);
	CHECK_EQ(ncmp, 999); /* already sorted: one comparison per element */
}

TEST(merge_sort)
{
	static uint32_t a[1 << 16];
	unsigned long limit = (1ul << 16) * 16; /* n * log2(n) */

	CHECK_EQ(check_patterns(msort_wrap, 1u << 20), 0);
	CHECK(stable(msort_wrap));
	CHECK(odd_size(msort_wrap));
	for (size_t i = 0; i < 1u << 16; i++)
		a[i] = (uint32_t)rand();
	msort_buf = malloc(sizeof(a));
	ncmp = 0;
	msort(a, 1u << 16, 4, cmp_u32, msort_buf);
	free(msort_buf);
	CHECK(is_sorted_u32(a, 1u << 16));
	CHECK(ncmp > 0 && ncmp <= limit);
}

TEST(heap_sort)
{
	static uint32_t a[1 << 16];
	unsigned long limit = 2 * (1ul << 16) * 16; /* 2 n log2(n): two compares per level */

	CHECK_EQ(check_patterns(hsort, 1u << 20), 0);
	CHECK(odd_size(hsort));
	for (int pat = 0; pat < 2; pat++) {
		for (size_t i = 0; i < 1u << 16; i++)
			a[i] = pat ? (uint32_t)i : (uint32_t)rand();
		ncmp = 0;
		hsort(a, 1u << 16, 4, cmp_u32);
		CHECK(is_sorted_u32(a, 1u << 16));
		CHECK(ncmp > 0 && ncmp <= limit); /* no worst case, unlike quicksort */
	}
}

int main(void)
{
	srand(31);
	RUN(insertion_sort);
	RUN(merge_sort);
	RUN(heap_sort);
	return check_summary();
}
