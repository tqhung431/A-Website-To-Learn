#include "region.hpp"

// TODO (Lab 4.2).
//  - region_insert: reject size 0 and overflow (InsertStatus::invalid). Walk down from the
//    root with
//        BstNode **link = &root.node, *parent = nullptr;
//    going left if r ends before cur starts, right if r starts after cur ends, and returning
//    InsertStatus::overlap (and *clash = cur) otherwise. Then bst_link_node(r.node, parent, link).
//    Compare with last() (inclusive), never base + size: it can overflow to 0.
//  - region_find: the same walk, comparing addr with cur->base and cur->last().

InsertStatus region_insert(BstRoot &root, Region &r, Region **clash)
{
	(void)root;
	(void)r;
	(void)clash;
	return InsertStatus::invalid;
}

Region *region_find(const BstRoot &root, std::uint64_t addr)
{
	(void)root;
	(void)addr;
	return nullptr;
}
