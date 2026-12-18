// Lab 1.2: implement the five ListHead member functions below.
#ifndef LIST_HPP
#define LIST_HPP

#include "list_common.hpp"

// An empty list is a head that points to itself in both directions.
inline void ListHead::init()
{
	// TODO
}

inline bool ListHead::empty() const
{
	// TODO
	return true;
}

// Insert n right after *this (stack order: LIFO).
inline void ListHead::add(ListHead &n)
{
	// TODO: four pointer writes. Draw the boxes first.
	(void)n;
}

// Insert n right before *this, i.e. at the end of the list (queue order: FIFO).
inline void ListHead::add_tail(ListHead &n)
{
	// TODO: the same four writes, with prev as the left neighbour.
	(void)n;
}

// Unlink *this: its neighbours point to each other. Then set next and prev to nullptr,
// so a use after removal crashes at once instead of corrupting the list.
inline void ListHead::del()
{
	// TODO
}

#endif
