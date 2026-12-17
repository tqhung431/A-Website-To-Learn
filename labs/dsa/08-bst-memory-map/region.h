/*
 * A memory map: non-overlapping address ranges [base, base + size) kept in a BST
 * ordered by base. Think of the `reg` properties of every node in a device tree, or
 * the regions the kernel's vmalloc keeps in an rbtree (vmap_area_root).
 */
#ifndef REGION_H
#define REGION_H

#include <stdint.h>

#include "bst.h"

struct region {
	uint64_t base, size;
	const char *name;
	struct bst_node node;
};

/* Last address inside r. Using the inclusive end lets a region end exactly at 2^64. */
static inline uint64_t region_last(const struct region *r)
{
	return r->base + r->size - 1;
}

/*
 * Lab 4.2 (region.c). Insert r, keyed by base.
 *   0        inserted
 *   -EINVAL  size is 0, or base + size - 1 overflows past 2^64 - 1
 *   -EEXIST  r overlaps an existing region; *clash (if clash != NULL) points to one
 *            of the regions it overlaps
 */
int region_insert(struct bst_root *root, struct region *r, struct region **clash);

/* Lab 4.2 (region.c). The region containing addr, or NULL. O(height). */
struct region *region_find(const struct bst_root *root, uint64_t addr);

/* Given: remove r from the map. */
static inline void region_erase(struct bst_root *root, struct region *r)
{
	bst_erase(&r->node, root);
}

#endif
