#include "bst.hpp"

// TODO (Lab 4.2).
//  - bst_first: the leftmost node.
//  - bst_next:  if node has a right subtree, the leftmost node there; otherwise climb the
//               parents until you arrive from a LEFT child: that parent is next.
//  - bst_erase: three cases (no left child / no right child / two children). For two
//               children, the successor y = leftmost(z.right) takes z's place: relink y,
//               do NOT copy keys (the tree is intrusive). A helper transplant(root, u, v)
//               that puts subtree v where u was makes it short. Finally set z's three
//               pointers to nullptr.

BstNode *bst_first(const BstRoot &root)
{
	(void)root;
	return nullptr;
}

BstNode *bst_next(const BstNode &node)
{
	(void)node;
	return nullptr;
}

void bst_erase(BstNode &node, BstRoot &root)
{
	(void)node;
	(void)root;
}
