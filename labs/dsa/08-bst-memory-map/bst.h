/*
 * Intrusive binary search tree with parent pointers: the same shape as the kernel's
 * struct rb_node / struct rb_root (include/linux/rbtree.h), minus the colour bit and
 * the rebalancing. The tree only links nodes; ordering is done by the code that
 * embeds a bst_node, exactly like with rbtree.
 */
#ifndef BST_H
#define BST_H

#include <stddef.h>

struct bst_node {
	struct bst_node *left, *right, *parent;
};

struct bst_root {
	struct bst_node *node;
};

#define BST_ROOT_INIT { NULL }

#define container_of(ptr, type, member) \
	((type *)(void *)((char *)(ptr) - offsetof(type, member)))
#define bst_entry(ptr, type, member) container_of(ptr, type, member)

/*
 * Attach `node` at *link, a NULL child pointer of `parent` found by the caller's
 * search (or &root->node with parent NULL). Same contract as rb_link_node().
 */
static inline void bst_link_node(struct bst_node *node, struct bst_node *parent,
				 struct bst_node **link)
{
	node->left = node->right = NULL;
	node->parent = parent;
	*link = node;
}

/* Given (bst_common.c). */
size_t bst_height(const struct bst_root *root);     /* 0 for an empty tree */
long bst_check_links(const struct bst_root *root);  /* node count, or -1 if a parent link is wrong */

/* Lab 4.2 (bst.c). */
struct bst_node *bst_first(const struct bst_root *root);   /* leftmost, or NULL */
struct bst_node *bst_next(const struct bst_node *node);    /* in-order successor, or NULL */
void bst_erase(struct bst_node *node, struct bst_root *root);

#endif
