#include <errno.h>

#include "hmap.h"

/*
 * TODO (Lab 3.1). All three functions walk the same probe sequence:
 *
 *     i = m->hash(key, m->bits);  then  i = (i + 1) & (m->cap - 1);  at most m->cap steps
 *
 *  - get: stop at an EMPTY slot (key absent) or a USED slot with this key (found).
 *         A DELETED slot does NOT stop the search: the key may be further along.
 *  - put: if the key exists, update it. Otherwise insert into the FIRST DELETED slot
 *         seen on the way, or else the EMPTY slot that ended the search.
 *         Refuse a new key with -ENOSPC when m->used == m->max_used.
 *  - del: mark the slot DELETED (never EMPTY: that would cut other keys' chains).
 *  Keep m->used and m->deleted up to date.
 */

int hmap_put(struct hmap *m, uint32_t key, uint32_t value)
{
	(void)m;
	(void)key;
	(void)value;
	return -ENOSYS;
}

int hmap_get(const struct hmap *m, uint32_t key, uint32_t *value)
{
	(void)m;
	(void)key;
	(void)value;
	return -ENOSYS;
}

int hmap_del(struct hmap *m, uint32_t key)
{
	(void)m;
	(void)key;
	return -ENOSYS;
}
