#include "bst.h"

/*
 * TODO (Lab 4.2).
 *  - bst_first: the leftmost node.
 *  - bst_next:  if node has a right subtree, the leftmost node there; otherwise climb
 *               the parents until you arrive from a LEFT child: that parent is next.
 *  - bst_erase: three cases (no left child / no right child / two children). For two
 *               children, the successor y = leftmost(z->right) takes z's place: relink
 *               y, do NOT copy keys (the tree is intrusive). A helper
 *               transplant(root, u, v) that puts subtree v where u was makes it short.
 *               Finally set z's three pointers to NULL.
 */

struct bst_node *bst_first(const struct bst_root *root)
{
	(void)root;
	return NULL;
}

struct bst_node *bst_next(const struct bst_node *node)
{
	(void)node;
	return NULL;
}

void bst_erase(struct bst_node *node, struct bst_root *root)
{
	(void)node;
	(void)root;
}
