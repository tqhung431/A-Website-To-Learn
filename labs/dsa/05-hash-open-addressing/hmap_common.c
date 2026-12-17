/* Given code: hash functions, init and the probe counter used by the stats tool. */
#include <errno.h>
#include <string.h>

#include "hmap.h"

#define GOLDEN_RATIO_32 0x61C88647u /* 2^32 / phi, as in include/linux/hash.h */

uint32_t hash_identity(uint32_t key, unsigned bits)
{
	return key & ((1u << bits) - 1);
}

uint32_t hash_golden(uint32_t key, unsigned bits)
{
	/* Multiply, then keep the HIGH bits: they depend on every bit of the key. */
	return (uint32_t)(key * GOLDEN_RATIO_32) >> (32 - bits);
}

int hmap_init(struct hmap *m, struct hmap_slot *storage, uint32_t cap, hmap_hash_fn hash)
{
	unsigned bits = 0;

	if (!storage || !hash || cap < 4 || cap > (1u << 24) || (cap & (cap - 1)))
		return -EINVAL;
	while ((1u << bits) < cap)
		bits++;
	memset(storage, 0, cap * sizeof(*storage)); /* all SLOT_EMPTY */
	*m = (struct hmap){
		.slots = storage, .cap = cap, .bits = bits,
		.max_used = cap / 4 * 3, .hash = hash,
	};
	return 0;
}

uint32_t hmap_probes(const struct hmap *m, uint32_t key)
{
	uint32_t i = m->hash(key, m->bits), n = 0;

	while (n < m->cap) {
		const struct hmap_slot *s = &m->slots[i];

		n++;
		if (s->state == SLOT_EMPTY || (s->state == SLOT_USED && s->key == key))
			break;
		i = (i + 1) & (m->cap - 1);
	}
	return n;
}
