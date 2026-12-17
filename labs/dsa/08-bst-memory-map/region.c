#include <errno.h>
#include <stddef.h>

#include "region.h"

/*
 * TODO (Lab 4.2).
 *  - region_insert: reject size 0 and overflow (-EINVAL). Walk down from the root with
 *      struct bst_node **link = &root->node, *parent = NULL;
 *    going left if r ends before cur starts, right if r starts after cur ends, and
 *    returning -EEXIST (and *clash = cur) otherwise. Then bst_link_node(&r->node, parent, link).
 *    Compare with region_last() (inclusive), never base + size: it can overflow to 0.
 *  - region_find: the same walk, comparing addr with cur->base and region_last(cur).
 */

int region_insert(struct bst_root *root, struct region *r, struct region **clash)
{
	(void)root;
	(void)r;
	(void)clash;
	return -ENOSYS;
}

struct region *region_find(const struct bst_root *root, uint64_t addr)
{
	(void)root;
	(void)addr;
	return NULL;
}
