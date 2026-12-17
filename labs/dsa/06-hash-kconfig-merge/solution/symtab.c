#define _POSIX_C_SOURCE 200809L /* strdup */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "symtab.h"

uint32_t fnv1a(const char *s)
{
	uint32_t h = 2166136261u; /* FNV offset basis */

	for (; *s; s++) {
		h ^= (uint8_t)*s;
		h *= 16777619u; /* FNV prime */
	}
	return h;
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
	struct sym *s;

	hlist_for_each_entry(s, bucket(t, name), hnode)
		if (strcmp(s->name, name) == 0)
			return s;
	return NULL;
}

int symtab_set(struct symtab *t, const char *name, const char *value)
{
	struct sym *s = symtab_find(t, name);
	char *v;

	if (s) {
		if (strcmp(s->value, value) == 0)
			return 2;
		v = strdup(value);
		if (!v)
			return -ENOMEM; /* the old value is kept */
		free(s->value);
		s->value = v;
		return 1;
	}

	s = calloc(1, sizeof(*s));
	if (!s)
		return -ENOMEM;
	s->name = strdup(name);
	s->value = strdup(value);
	if (!s->name || !s->value) {
		free(s->name);
		free(s->value);
		free(s);
		return -ENOMEM;
	}
	hlist_add_head(&s->hnode, bucket(t, name));
	list_add_tail(&s->order, &t->all);
	t->count++;
	return 0;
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
