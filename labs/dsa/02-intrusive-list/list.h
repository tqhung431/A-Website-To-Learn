/* Lab 1.2: implement the five list primitives below. */
#ifndef LIST_H
#define LIST_H

#include <stdbool.h>

#include "list_common.h"

/* An empty list is a head that points to itself in both directions. */
static inline void INIT_LIST_HEAD(struct list_head *h)
{
	/* TODO */
	(void)h;
}

static inline bool list_empty(const struct list_head *h)
{
	/* TODO */
	(void)h;
	return true;
}

/* Insert `n` right after `head` (stack order: LIFO). */
static inline void list_add(struct list_head *n, struct list_head *head)
{
	/* TODO: four pointer writes. Draw the boxes first. */
	(void)n;
	(void)head;
}

/* Insert `n` right before `head`, i.e. at the end of the list (queue order: FIFO). */
static inline void list_add_tail(struct list_head *n, struct list_head *head)
{
	/* TODO: the same four writes, with head->prev as the left neighbour. */
	(void)n;
	(void)head;
}

/* Unlink `e` from whatever list it is on, then set e->next and e->prev to NULL
 * so that a use-after-delete crashes immediately instead of corrupting memory. */
static inline void list_del(struct list_head *e)
{
	/* TODO */
	(void)e;
}

#endif
