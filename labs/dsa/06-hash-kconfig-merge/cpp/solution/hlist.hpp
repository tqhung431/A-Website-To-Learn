// Singly linked list with a one-pointer head, for hash buckets: the same design as
// hlist_head / hlist_node in include/linux/list.h.
//
// A bucket head is ONE pointer (T *), half the size of a doubly linked head, which matters
// when a table has thousands of buckets. Each node keeps `pprev`: the address of the pointer
// that points to it (either the bucket head or the previous node's next). That lets a node
// unlink itself in O(1) without knowing whether it is first in its bucket.
//
// T is any type with members `T *next` and `T **pprev`.
#ifndef HLIST_HPP
#define HLIST_HPP

// Insert n at the front of the bucket whose head pointer is `first`.
template <typename T>
void hlist_add_head(T &n, T *&first)
{
	n.next = first;
	if (first)
		first->pprev = &n.next;
	first = &n;
	n.pprev = &first;
}

// Unlink n, then set n.next and n.pprev to nullptr.
template <typename T>
void hlist_del(T &n)
{
	T *next = n.next;

	*n.pprev = next; // whoever pointed at n now points past it
	if (next)
		next->pprev = n.pprev;
	n.next = nullptr;
	n.pprev = nullptr;
}

#endif
