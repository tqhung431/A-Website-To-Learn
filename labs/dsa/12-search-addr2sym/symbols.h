/*
 * Resolve code addresses to "function+offset/size", like the kernel's %pS and
 * kallsyms_lookup(), from an `nm` / System.map style symbol list.
 */
#ifndef SYMBOLS_H
#define SYMBOLS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define SYM_NAME 64

struct sym {
	uint64_t addr;
	char type;            /* nm type letter: T/t = code, D/d = data, ... */
	char name[SYM_NAME];
};

struct symtab {
	struct sym *s;
	size_t n;
};

/*
 * Lab 6.2 (search.c).
 *
 * partition_point: for a predicate that is true for i < k and false for i >= k (over
 * 0 <= i < n), return k. Binary search with O(log n) calls to pred. Must work for any
 * n up to SIZE_MAX: compute the middle without overflowing.
 */
size_t partition_point(size_t n, bool (*pred)(size_t i, const void *ctx), const void *ctx);

/* qsort comparator for struct sym: by address, then by name. */
int sym_cmp(const void *a, const void *b);

/*
 * The symbol containing addr in a table sorted with sym_cmp: the one with the largest
 * address <= addr; when several share that address, the first of them (by name).
 * *offset = addr - sym->addr; *size = next larger address - sym->addr, or 0 for the
 * last address in the table. NULL if addr is below the first symbol.
 */
const struct sym *sym_lookup(const struct symtab *t, uint64_t addr, uint64_t *offset,
			     uint64_t *size);

/* Given (symbols_common.c). */
int symtab_load(struct symtab *t, FILE *f); /* lines "ADDR TYPE NAME"; keeps T/t/W/w only */
void symtab_free(struct symtab *t);

#endif
