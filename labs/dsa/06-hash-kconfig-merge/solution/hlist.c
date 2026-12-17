#include "hlist.h"

void hlist_add_head(struct hlist_node *n, struct hlist_head *h)
{
	struct hlist_node *first = h->first;

	n->next = first;
	if (first)
		first->pprev = &n->next;
	h->first = n;
	n->pprev = &h->first;
}

void hlist_del(struct hlist_node *n)
{
	struct hlist_node *next = n->next;

	*n->pprev = next; /* whoever pointed at n now points past it */
	if (next)
		next->pprev = n->pprev;
	n->next = NULL;
	n->pprev = NULL;
}
