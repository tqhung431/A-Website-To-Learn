#include <string.h>

#include "symbols.h"

size_t partition_point(size_t n, bool (*pred)(size_t i, const void *ctx), const void *ctx)
{
	size_t lo = 0, hi = n; /* invariant: pred true below lo, false at and above hi */

	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2; /* (lo + hi) / 2 overflows for large n */

		if (pred(mid, ctx))
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo;
}

int sym_cmp(const void *a, const void *b)
{
	const struct sym *x = a, *y = b;

	if (x->addr != y->addr)
		return x->addr < y->addr ? -1 : 1; /* not (int)(x->addr - y->addr): 64-bit wraps */
	return strcmp(x->name, y->name);
}

struct key {
	const struct sym *s;
	uint64_t addr;
};

static bool addr_le(size_t i, const void *ctx) /* s[i].addr <= addr */
{
	const struct key *k = ctx;

	return k->s[i].addr <= k->addr;
}

static bool addr_lt(size_t i, const void *ctx) /* s[i].addr < addr */
{
	const struct key *k = ctx;

	return k->s[i].addr < k->addr;
}

const struct sym *sym_lookup(const struct symtab *t, uint64_t addr, uint64_t *offset,
			     uint64_t *size)
{
	struct key k = { t->s, addr };
	size_t ub = partition_point(t->n, addr_le, &k), first;

	if (ub == 0)
		return NULL; /* below the first symbol */
	k.addr = t->s[ub - 1].addr;
	first = partition_point(ub, addr_lt, &k); /* first symbol at that address */
	*offset = addr - t->s[first].addr;
	*size = ub < t->n ? t->s[ub].addr - t->s[first].addr : 0;
	return &t->s[first];
}
