/*
 * Singly linked list with a one-pointer head, for hash buckets — the same design
 * as hlist_head / hlist_node in include/linux/list.h.
 *
 * A bucket head is ONE pointer (half the size of a list_head), which matters when a
 * table has thousands of buckets. The node keeps `pprev`: the address of the pointer
 * that points to it (either head->first or the previous node's next). That lets a
 * node unlink itself in O(1) without knowing whether it is first in the bucket.
 */
#ifndef HLIST_H
#define HLIST_H

#include <stdbool.h>
#include <stddef.h>

#include "list_common.h" /* container_of */

struct hlist_node {
	struct hlist_node *next, **pprev;
};

struct hlist_head {
	struct hlist_node *first;
};

#define hlist_entry(ptr, type, member) container_of(ptr, type, member)

static inline bool hlist_empty(const struct hlist_head *h)
{
	return h->first == NULL;
}

/* Iterate over entries; pos is NULL after the loop if nothing broke out of it. */
#define hlist_for_each_entry(pos, head, member)                                         \
	for (pos = (head)->first ? hlist_entry((head)->first, __typeof__(*pos), member) : NULL; \
	     pos;                                                                       \
	     pos = pos->member.next ? hlist_entry(pos->member.next, __typeof__(*pos), member) : NULL)

/* Insert n at the front of the bucket (hlist.c, Lab 3.2). */
void hlist_add_head(struct hlist_node *n, struct hlist_head *h);

/* Unlink n, then set n->next = NULL and n->pprev = NULL (hlist.c, Lab 3.2). */
void hlist_del(struct hlist_node *n);

#endif
