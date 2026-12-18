// A memory map: non-overlapping address ranges [base, base + size) kept in a BST ordered by
// base. Think of the `reg` properties of every node in a device tree, or the regions the
// kernel's vmalloc keeps in an rbtree (vmap_area_root).
#ifndef REGION_HPP
#define REGION_HPP

#include <cstdint>

#include "bst.hpp"

struct Region {
	std::uint64_t base = 0, size = 0;
	const char *name = "";
	BstNode node;

	// Last address inside the region. The inclusive end lets a region end exactly at 2^64.
	std::uint64_t last() const { return base + size - 1; }
};

inline Region *region_of(BstNode *n)
{
	return container_of(n, Region, node);
}

enum class InsertStatus {
	ok,
	invalid, // size is 0, or base + size - 1 overflows past 2^64 - 1
	overlap, // r overlaps an existing region; *clash (if clash != nullptr) is one of them
};

// Lab 4.2 (region.cpp). Insert r, keyed by base.
InsertStatus region_insert(BstRoot &root, Region &r, Region **clash = nullptr);

// Lab 4.2 (region.cpp). The region containing addr, or nullptr. O(height).
Region *region_find(const BstRoot &root, std::uint64_t addr);

// Given: remove r from the map.
inline void region_erase(BstRoot &root, Region &r)
{
	bst_erase(r.node, root);
}

#endif
