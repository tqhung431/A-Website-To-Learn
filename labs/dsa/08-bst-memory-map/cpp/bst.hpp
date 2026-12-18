// Intrusive binary search tree with parent pointers: the same shape as the kernel's
// struct rb_node / struct rb_root (include/linux/rbtree.h), minus the colour bit and the
// rebalancing. The tree only links nodes; ordering is done by the code that embeds a
// BstNode, exactly like with rbtree.
#ifndef BST_HPP
#define BST_HPP

#include <cstddef>

struct BstNode {
	BstNode *left = nullptr, *right = nullptr, *parent = nullptr;
};

struct BstRoot {
	BstNode *node = nullptr;
};

// From a pointer to `member` inside a `type`, a pointer to the whole `type` (a
// standard-layout type: offsetof is only defined for those).
#define container_of(ptr, type, member) \
	(reinterpret_cast<type *>(reinterpret_cast<char *>(ptr) - offsetof(type, member)))

// Attach `node` at *link, a null child pointer of `parent` found by the caller's search
// (or &root.node with parent nullptr). Same contract as rb_link_node().
inline void bst_link_node(BstNode &node, BstNode *parent, BstNode **link)
{
	node.left = node.right = nullptr;
	node.parent = parent;
	*link = &node;
}

// Given (bst_common.cpp).
std::size_t bst_height(const BstRoot &root); // 0 for an empty tree
long bst_check_links(const BstRoot &root);   // node count, or -1 if a parent link is wrong

// Lab 4.2 (bst.cpp).
BstNode *bst_first(const BstRoot &root);  // leftmost, or nullptr
BstNode *bst_next(const BstNode &node);   // in-order successor, or nullptr
void bst_erase(BstNode &node, BstRoot &root);

#endif
