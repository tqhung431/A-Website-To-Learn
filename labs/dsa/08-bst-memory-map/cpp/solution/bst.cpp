#include "bst.hpp"

static BstNode *leftmost(BstNode *n)
{
	while (n->left)
		n = n->left;
	return n;
}

BstNode *bst_first(const BstRoot &root)
{
	return root.node ? leftmost(root.node) : nullptr;
}

BstNode *bst_next(const BstNode &node)
{
	const BstNode *n = &node, *p;

	if (n->right)
		return leftmost(n->right);
	// No right subtree: climb until we come up from a LEFT child.
	while ((p = n->parent) && n == p->right)
		n = p;
	return const_cast<BstNode *>(p);
}

// Replace subtree u by subtree v in u's parent (or as the root).
static void transplant(BstRoot &root, BstNode *u, BstNode *v)
{
	if (!u->parent)
		root.node = v;
	else if (u == u->parent->left)
		u->parent->left = v;
	else
		u->parent->right = v;
	if (v)
		v->parent = u->parent;
}

void bst_erase(BstNode &z, BstRoot &root)
{
	if (!z.left) {
		transplant(root, &z, z.right);
	} else if (!z.right) {
		transplant(root, &z, z.left);
	} else {
		// Two children: the successor y (leftmost of the right subtree) takes z's place.
		// Move the NODE, never copy keys: other code holds pointers to it.
		BstNode *y = leftmost(z.right);

		if (y->parent != &z) {
			transplant(root, y, y->right);
			y->right = z.right;
			y->right->parent = y;
		}
		transplant(root, &z, y);
		y->left = z.left;
		y->left->parent = y;
	}
	z.left = z.right = z.parent = nullptr;
}
