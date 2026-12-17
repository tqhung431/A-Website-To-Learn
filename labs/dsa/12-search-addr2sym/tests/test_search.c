#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "symbols.h"

static unsigned long calls;

static bool below(size_t i, const void *ctx) /* true for i < *(size_t *)ctx */
{
	/* A correct search needs at most 65 calls. After 200 the search has gone wrong
	 * (e.g. lo + hi overflowed and lo moved backwards): answer false from now on so
	 * that hi shrinks and the loop ends instead of hanging the test. */
	if (++calls > 200)
		return false;
	return i < *(const size_t *)ctx;
}

TEST(partition_point_small)
{
	size_t k;

	for (size_t n = 0; n < 20; n++)
		for (k = 0; k <= n; k++) {
			calls = 0;
			CHECK_EQ(partition_point(n, below, &k), k);
		}
}

/* A "virtual array" of almost SIZE_MAX elements: only the predicate exists. */
TEST(partition_point_huge_n)
{
	const size_t n = SIZE_MAX - 3;
	const size_t ks[] = { 0, 1, SIZE_MAX / 2, SIZE_MAX / 2 + 7, n - 1, n };

	for (size_t i = 0; i < sizeof(ks) / sizeof(ks[0]); i++) {
		size_t k = ks[i];

		calls = 0;
		CHECK(partition_point(n, below, &k) == k);
		CHECK(calls <= 65); /* log2(2^64) + 1 */
	}
}

TEST(sym_cmp_orders_64bit_addresses)
{
	struct sym a = { 0x0000000000001000, 'T', "low" };
	struct sym b = { 0xffff800008000000, 'T', "high" };
	struct sym c = { 0x0000000100001000, 'T', "above_4g" }; /* differs from a by 2^32 */
	struct sym d = { 0xffff800008000000, 'T', "alias" };

	CHECK(sym_cmp(&a, &b) < 0);
	CHECK(sym_cmp(&b, &a) > 0);
	CHECK(sym_cmp(&a, &c) < 0);
	CHECK(sym_cmp(&c, &a) > 0);
	CHECK(sym_cmp(&d, &b) < 0); /* same address: "alias" < "high" */
	CHECK(sym_cmp(&b, &b) == 0);
}

TEST(lookup_edges)
{
	struct sym s[] = {
		{ 0x1000, 'T', "first" },
		{ 0x1040, 'T', "__memcpy" },
		{ 0x1040, 'T', "memcpy" }, /* alias at the same address */
		{ 0x1100, 'T', "last" },
	};
	struct symtab t = { s, 4 };
	uint64_t off = 99, size = 99;
	const struct sym *r;

	CHECK(sym_lookup(&t, 0x0fff, &off, &size) == NULL);
	r = sym_lookup(&t, 0x1000, &off, &size);
	CHECK(r == &s[0] && off == 0 && size == 0x40);
	r = sym_lookup(&t, 0x103f, &off, &size);
	CHECK(r == &s[0] && off == 0x3f);
	r = sym_lookup(&t, 0x1044, &off, &size);
	CHECK(r == &s[1]); /* the first name at that address */
	CHECK(off == 4 && size == 0xc0);
	r = sym_lookup(&t, 0x1180, &off, &size);
	CHECK(r == &s[3] && off == 0x80 && size == 0); /* last: size unknown */
	t.n = 0;
	CHECK(sym_lookup(&t, 0x1000, &off, &size) == NULL);
}

TEST(sample_system_map)
{
	FILE *f = fopen("samples/System.map", "r");
	struct symtab t;
	uint64_t off, size;
	const struct sym *r;
	int sorted = 1;

	CHECK(f != NULL);
	if (!f)
		return;
	CHECK_EQ(symtab_load(&t, f), 0);
	fclose(f);
	CHECK_EQ(t.n, 53); /* the two data symbols are skipped */
	qsort(t.s, t.n, sizeof(t.s[0]), sym_cmp);
	for (size_t i = 1; i < t.n; i++)
		if (t.s[i - 1].addr > t.s[i].addr)
			sorted = 0;
	CHECK(sorted);
	r = sym_lookup(&t, 0xffff80000800231c, &off, &size); /* pc from samples/oops.txt */
	CHECK(r && strcmp(r->name, "mydrv_read_reg") == 0);
	CHECK(off == 0x1c && size == 0x2c0);
	r = sym_lookup(&t, 0xffff800008000b40, &off, &size);
	CHECK(r && strcmp(r->name, "__memcpy") == 0);
	symtab_free(&t);
}

/* Random tables against a linear scan. */
TEST(matches_linear_scan)
{
	enum { N = 5000 };
	static struct sym s[N];
	struct symtab t = { s, N };
	int bad = 0;

	srand(37);
	for (int i = 0; i < N; i++) {
		s[i].addr = 0xffff800008000000 + (uint64_t)(rand() % 200000) * 4;
		s[i].type = 'T';
		snprintf(s[i].name, SYM_NAME, "f%d", rand() % 1000);
	}
	qsort(s, N, sizeof(s[0]), sym_cmp);
	for (int q = 0; q < 20000; q++) {
		uint64_t a = 0xffff800008000000 + (uint64_t)(rand() % 820000) - 1000, off, size;
		const struct sym *r = sym_lookup(&t, a, &off, &size), *want = NULL;
		uint64_t want_size = 0;

		for (int i = 0; i < N; i++) /* largest address <= a; first among equals */
			if (s[i].addr <= a && (!want || s[i].addr > want->addr))
				want = &s[i];
		for (int i = 0; want && i < N; i++)
			if (s[i].addr > want->addr) {
				want_size = s[i].addr - want->addr;
				break;
			}
		if (r != want || (want && (off != a - want->addr || size != want_size)))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

int main(void)
{
	RUN(partition_point_small);
	RUN(partition_point_huge_n);
	RUN(sym_cmp_orders_64bit_addresses);
	RUN(lookup_edges);
	RUN(sample_system_map);
	RUN(matches_linear_scan);
	return check_summary();
}
