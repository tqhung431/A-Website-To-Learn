#ifndef HMAP_H
#define HMAP_H

#include <stdint.h>

/*
 * Fixed-capacity hash map uint32_t -> uint32_t with open addressing and linear
 * probing. The caller owns the slot array (static storage, no malloc), e.g. a
 * table from CAN identifier to handler index in a firmware.
 *
 * Every slot is EMPTY, USED or DELETED (a "tombstone"). Any key value is allowed,
 * including 0 and UINT32_MAX, because the state is kept separately from the key.
 */
enum slot_state { SLOT_EMPTY = 0, SLOT_USED, SLOT_DELETED };

struct hmap_slot {
	uint32_t key;
	uint32_t value;
	uint8_t state;
};

/* hash(key, bits) must return a value in [0, 2^bits). */
typedef uint32_t (*hmap_hash_fn)(uint32_t key, unsigned bits);

struct hmap {
	struct hmap_slot *slots;
	uint32_t cap;       /* power of two */
	unsigned bits;      /* cap == 1u << bits */
	uint32_t used;      /* USED slots */
	uint32_t deleted;   /* DELETED slots */
	uint32_t max_used;  /* load limit: 3/4 of cap */
	hmap_hash_fn hash;
};

/* Low bits of the key: what `key % cap` does. Terrible for aligned keys. */
uint32_t hash_identity(uint32_t key, unsigned bits);
/* Multiplicative (Fibonacci) hashing, the same as hash_32() in include/linux/hash.h. */
uint32_t hash_golden(uint32_t key, unsigned bits);

/* cap must be a power of two between 4 and 2^24. Clears the storage. 0 or -EINVAL. */
int hmap_init(struct hmap *m, struct hmap_slot *storage, uint32_t cap, hmap_hash_fn hash);

/* Insert or update. 0 on success; -ENOSPC if inserting a NEW key would exceed max_used. */
int hmap_put(struct hmap *m, uint32_t key, uint32_t value);

/* 0 and *value set, or -ENOENT. value may be NULL to only test membership. */
int hmap_get(const struct hmap *m, uint32_t key, uint32_t *value);

/* Remove key (leaves a tombstone). 0 or -ENOENT. */
int hmap_del(struct hmap *m, uint32_t key);

/* Number of slots inspected by hmap_get(key), found or not. For statistics. */
uint32_t hmap_probes(const struct hmap *m, uint32_t key);

#endif
