#include "hlist.h"

void hlist_add_head(struct hlist_node *n, struct hlist_head *h)
{
	/* TODO (Lab 3.2): n becomes h->first; the old first (if any) must now have
	 * pprev == &n->next. Four writes at most. */
	(void)n;
	(void)h;
}

void hlist_del(struct hlist_node *n)
{
	/* TODO (Lab 3.2): *n->pprev = n->next; fix the next node's pprev if there is
	 * one; then set both of n's pointers to NULL. */
	(void)n;
}
