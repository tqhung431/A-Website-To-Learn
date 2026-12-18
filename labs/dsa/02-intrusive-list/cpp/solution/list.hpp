#ifndef LIST_HPP
#define LIST_HPP

#include "list_common.hpp"

inline void ListHead::init()
{
	next = this;
	prev = this;
}

inline bool ListHead::empty() const
{
	return next == this;
}

// Link n between two nodes that are known to be adjacent.
inline void list_insert_between(ListHead &n, ListHead *prev, ListHead *next)
{
	next->prev = &n;
	n.next = next;
	n.prev = prev;
	prev->next = &n;
}

inline void ListHead::add(ListHead &n)
{
	list_insert_between(n, this, next);
}

inline void ListHead::add_tail(ListHead &n)
{
	list_insert_between(n, prev, this);
}

inline void ListHead::del()
{
	next->prev = prev;
	prev->next = next;
	next = nullptr; // the kernel uses LIST_POISON1/2 for the same purpose
	prev = nullptr;
}

#endif
