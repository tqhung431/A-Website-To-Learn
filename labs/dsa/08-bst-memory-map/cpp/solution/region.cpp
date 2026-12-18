#include "region.hpp"

InsertStatus region_insert(BstRoot &root, Region &r, Region **clash)
{
	BstNode **link = &root.node, *parent = nullptr;

	if (r.size == 0 || r.base + (r.size - 1) < r.base)
		return InsertStatus::invalid;
	while (*link) {
		Region *cur = region_of(*link);

		parent = *link;
		if (r.last() < cur->base) {
			link = &(*link)->left;
		} else if (r.base > cur->last()) {
			link = &(*link)->right;
		} else {
			// Disjoint regions sorted by base: anything that is neither fully left
			// nor fully right of cur overlaps cur.
			if (clash)
				*clash = cur;
			return InsertStatus::overlap;
		}
	}
	bst_link_node(r.node, parent, link);
	return InsertStatus::ok;
}

Region *region_find(const BstRoot &root, std::uint64_t addr)
{
	BstNode *n = root.node;

	while (n) {
		Region *cur = region_of(n);

		if (addr < cur->base)
			n = n->left;
		else if (addr > cur->last())
			n = n->right;
		else
			return cur;
	}
	return nullptr;
}
