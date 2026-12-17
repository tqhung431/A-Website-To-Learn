#include <errno.h>
#include <stddef.h>

#include "hmap.h"

/* Index of the USED slot holding key, or -1. Optionally reports the first tombstone
 * and the EMPTY slot that ended the walk, for hmap_put. */
static long find(const struct hmap *m, uint32_t key, long *first_deleted, long *empty)
{
	uint32_t i = m->hash(key, m->bits);

	if (first_deleted)
		*first_deleted = -1;
	if (empty)
		*empty = -1;
	for (uint32_t n = 0; n < m->cap; n++, i = (i + 1) & (m->cap - 1)) {
		const struct hmap_slot *s = &m->slots[i];

		if (s->state == SLOT_EMPTY) {
			if (empty)
				*empty = i;
			return -1;
		}
		if (s->state == SLOT_DELETED) {
			if (first_deleted && *first_deleted < 0)
				*first_deleted = i;
			continue; /* the key may live past a tombstone */
		}
		if (s->key == key)
			return i;
	}
	return -1; /* walked the whole table: no EMPTY slot left */
}

int hmap_put(struct hmap *m, uint32_t key, uint32_t value)
{
	long del, empty, i = find(m, key, &del, &empty);

	if (i >= 0) {
		m->slots[i].value = value;
		return 0;
	}
	if (m->used == m->max_used)
		return -ENOSPC;
	if (del >= 0) {
		i = del; /* reuse a tombstone: shortens future searches */
		m->deleted--;
	} else if (empty >= 0) {
		i = empty;
	} else {
		return -ENOSPC; /* cannot happen while used < max_used < cap */
	}
	m->slots[i] = (struct hmap_slot){ .key = key, .value = value, .state = SLOT_USED };
	m->used++;
	return 0;
}

int hmap_get(const struct hmap *m, uint32_t key, uint32_t *value)
{
	long i = find(m, key, NULL, NULL);

	if (i < 0)
		return -ENOENT;
	if (value)
		*value = m->slots[i].value;
	return 0;
}

int hmap_del(struct hmap *m, uint32_t key)
{
	long i = find(m, key, NULL, NULL);

	if (i < 0)
		return -ENOENT;
	m->slots[i].state = SLOT_DELETED;
	m->used--;
	m->deleted++;
	return 0;
}
