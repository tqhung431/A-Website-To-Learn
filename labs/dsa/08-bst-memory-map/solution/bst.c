#include "bst.h"

static struct bst_node *leftmost(struct bst_node *n)
{
	while (n->left)
		n = n->left;
	return n;
}

struct bst_node *bst_first(const struct bst_root *root)
{
	return root->node ? leftmost(root->node) : NULL;
}

struct bst_node *bst_next(const struct bst_node *node)
{
	const struct bst_node *p;

	if (node->right)
		return leftmost(node->right);
	/* No right subtree: climb until we come up from a LEFT child. */
	while ((p = node->parent) && node == p->right)
		node = p;
	return (struct bst_node *)p;
}

/* Replace subtree u by subtree v in u's parent (or as the root). */
static void transplant(struct bst_root *root, struct bst_node *u, struct bst_node *v)
{
	if (!u->parent)
		root->node = v;
	else if (u == u->parent->left)
		u->parent->left = v;
	else
		u->parent->right = v;
	if (v)
		v->parent = u->parent;
}

void bst_erase(struct bst_node *z, struct bst_root *root)
{
	if (!z->left) {
		transplant(root, z, z->right);
	} else if (!z->right) {
		transplant(root, z, z->left);
	} else {
		/* Two children: the successor y (leftmost of the right subtree) takes z's
		 * place. Move the NODE, never copy keys: other code holds pointers to it. */
		struct bst_node *y = leftmost(z->right);

		if (y->parent != z) {
			transplant(root, y, y->right);
			y->right = z->right;
			y->right->parent = y;
		}
		transplant(root, z, y);
		y->left = z->left;
		y->left->parent = y;
	}
	z->left = z->right = z->parent = NULL;
}
