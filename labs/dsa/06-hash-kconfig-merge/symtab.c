#define _POSIX_C_SOURCE 200809L /* strdup */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "symtab.h"

uint32_t fnv1a(const char *s)
{
	/*
	 * TODO (Lab 3.2): 32-bit FNV-1a.
	 *   h = 2166136261 (offset basis)
	 *   for each byte c: h ^= c; h *= 16777619 (FNV prime)
	 * Use uint8_t for the byte: plain char may be signed.
	 */
	(void)s;
	return 0;
}

static struct hlist_head *bucket(const struct symtab *t, const char *name)
{
	/* SYMTAB_SIZE is a power of two: keep the low bits. FNV-1a mixes well enough for
	 * that; for a weaker hash you would fold the high bits in first. */
	return (struct hlist_head *)&t->buckets[fnv1a(name) & (SYMTAB_SIZE - 1)];
}

void symtab_init(struct symtab *t)
{
	memset(t->buckets, 0, sizeof(t->buckets));
	INIT_LIST_HEAD(&t->all);
	t->count = 0;
}

void symtab_free(struct symtab *t)
{
	struct sym *s, *n;

	list_for_each_entry_safe(s, n, &t->all, order) {
		list_del(&s->order);
		hlist_del(&s->hnode);
		free(s->name);
		free(s->value);
		free(s);
	}
	symtab_init(t);
}

struct sym *symtab_find(const struct symtab *t, const char *name)
{
	/* TODO (Lab 3.2): walk bucket(t, name) with hlist_for_each_entry, compare with strcmp. */
	(void)bucket; /* remove these casts once you use the arguments */
	(void)t;
	(void)name;
	return NULL;
}

int symtab_set(struct symtab *t, const char *name, const char *value)
{
	/*
	 * TODO (Lab 3.2):
	 *  - existing symbol, same value      -> return 2
	 *  - existing symbol, other value     -> strdup the new value FIRST, then free the old; return 1
	 *  - new symbol -> calloc a struct sym, strdup name and value (free everything if any
	 *    allocation fails and return -ENOMEM), hlist_add_head into its bucket,
	 *    list_add_tail into t->all, t->count++; return 0
	 */
	(void)t;
	(void)name;
	(void)value;
	return -ENOSYS;
}

void symtab_stats(const struct symtab *t, size_t *longest, size_t *empty)
{
	*longest = 0;
	*empty = 0;
	for (size_t i = 0; i < SYMTAB_SIZE; i++) {
		size_t n = 0;

		for (const struct hlist_node *p = t->buckets[i].first; p; p = p->next)
			n++;
		if (n == 0)
			(*empty)++;
		if (n > *longest)
			*longest = n;
	}
}
