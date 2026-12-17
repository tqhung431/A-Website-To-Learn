#include <errno.h>
#include <stddef.h>

#include "region.h"

int region_insert(struct bst_root *root, struct region *r, struct region **clash)
{
	struct bst_node **link = &root->node, *parent = NULL;

	if (r->size == 0 || r->base + (r->size - 1) < r->base)
		return -EINVAL;
	while (*link) {
		struct region *cur = bst_entry(*link, struct region, node);

		parent = *link;
		if (region_last(r) < cur->base) {
			link = &(*link)->left;
		} else if (r->base > region_last(cur)) {
			link = &(*link)->right;
		} else {
			/* Disjoint regions sorted by base: anything that is neither fully left
			 * nor fully right of cur overlaps cur. */
			if (clash)
				*clash = cur;
			return -EEXIST;
		}
	}
	bst_link_node(&r->node, parent, link);
	return 0;
}

struct region *region_find(const struct bst_root *root, uint64_t addr)
{
	struct bst_node *n = root->node;

	while (n) {
		struct region *cur = bst_entry(n, struct region, node);

		if (addr < cur->base)
			n = n->left;
		else if (addr > region_last(cur))
			n = n->right;
		else
			return cur;
	}
	return NULL;
}
