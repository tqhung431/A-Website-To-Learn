/* Parts of the list API that are given: container_of and the iteration macros. */
#ifndef LIST_COMMON_H
#define LIST_COMMON_H

#include <stddef.h>

/* Circular doubly linked list node, embedded inside your own struct. */
struct list_head {
	struct list_head *next, *prev;
};

/*
 * container_of(ptr, type, member): from a pointer to `member` inside a `type`,
 * get back a pointer to the whole `type`. Same idea as include/linux/container_of.h.
 */
#define container_of(ptr, type, member) \
	((type *)((char *)(ptr) - offsetof(type, member)))

#define LIST_HEAD_INIT(name) { &(name), &(name) }
#define LIST_HEAD(name) struct list_head name = LIST_HEAD_INIT(name)

#define list_entry(ptr, type, member) container_of(ptr, type, member)
#define list_first_entry(head, type, member) list_entry((head)->next, type, member)

#define list_for_each(pos, head) \
	for (pos = (head)->next; pos != (head); pos = pos->next)

#define list_for_each_entry(pos, head, member)                                \
	for (pos = list_entry((head)->next, __typeof__(*pos), member);       \
	     &pos->member != (head);                                         \
	     pos = list_entry(pos->member.next, __typeof__(*pos), member))

/* Safe against removal of `pos`: `n` remembers the next entry beforehand. */
#define list_for_each_entry_safe(pos, n, head, member)                        \
	for (pos = list_entry((head)->next, __typeof__(*pos), member),       \
	     n = list_entry(pos->member.next, __typeof__(*pos), member);     \
	     &pos->member != (head);                                         \
	     pos = n, n = list_entry(n->member.next, __typeof__(*n), member))

#endif
