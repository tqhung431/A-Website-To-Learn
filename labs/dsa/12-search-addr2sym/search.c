#include <string.h>

#include "symbols.h"

/*
 * TODO (Lab 6.2).
 *
 * partition_point: keep lo = 0, hi = n with "pred is true below lo, false at/after hi".
 *   While lo < hi: mid = lo + (hi - lo) / 2; if pred(mid) lo = mid + 1, else hi = mid.
 *   Never write (lo + hi) / 2: the test uses n close to SIZE_MAX.
 *
 * sym_cmp: compare addresses with < and >, not by subtracting (uint64_t differences do
 *   not fit in an int). Equal addresses: strcmp the names.
 *
 * sym_lookup: ub = partition_point(n, "s[i].addr <= addr"). ub == 0: NULL.
 *   The answer's address is s[ub-1].addr; find the FIRST symbol with that address with a
 *   second partition_point over [0, ub) using "s[i].addr < that address".
 *   size = s[ub].addr - answer.addr if ub < n, else 0.
 *   (pred gets a const void *ctx: pass a pointer to a small struct with what it needs.)
 */

size_t partition_point(size_t n, bool (*pred)(size_t i, const void *ctx), const void *ctx)
{
	(void)n;
	(void)pred;
	(void)ctx;
	return 0;
}

int sym_cmp(const void *a, const void *b)
{
	(void)a;
	(void)b;
	return 0;
}

const struct sym *sym_lookup(const struct symtab *t, uint64_t addr, uint64_t *offset,
			     uint64_t *size)
{
	(void)t;
	(void)addr;
	(void)offset;
	(void)size;
	return NULL;
}
