#ifndef SYMTAB_H
#define SYMTAB_H

#include <stddef.h>
#include <stdint.h>

#include "hlist.h"
#include "list.h"

#define SYMTAB_BITS 9 /* 512 buckets: about 2 symbols per bucket for a big defconfig */
#define SYMTAB_SIZE (1u << SYMTAB_BITS)

/* One Kconfig symbol, e.g. name "CONFIG_VFAT_FS", value "y". */
struct sym {
	char *name;
	char *value;               /* "y", "m", "n" (from "# ... is not set"), or a literal */
	struct hlist_node hnode;   /* in its hash bucket */
	struct list_head order;    /* in first-seen order, for printing */
};

struct symtab {
	struct hlist_head buckets[SYMTAB_SIZE];
	struct list_head all;      /* every sym, in the order it was first set */
	size_t count;
};

/* 32-bit FNV-1a of a NUL-terminated string. */
uint32_t fnv1a(const char *s);

void symtab_init(struct symtab *t);
void symtab_free(struct symtab *t);

struct sym *symtab_find(const struct symtab *t, const char *name);

/*
 * Set name = value, copying both strings.
 * Returns 0 if the symbol is new, 1 if an existing value was replaced (the symbol keeps
 * its place in `all`), 2 if it already had exactly this value, -ENOMEM on allocation failure.
 */
int symtab_set(struct symtab *t, const char *name, const char *value);

/* Longest bucket and number of empty buckets, for the --stats option. */
void symtab_stats(const struct symtab *t, size_t *longest, size_t *empty);

#endif
