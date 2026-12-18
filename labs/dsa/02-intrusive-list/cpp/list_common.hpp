// Parts of the list API that are given: the node type, container_of and a typed view
// for iteration. You write the ListHead member functions in list.hpp.
#ifndef LIST_COMMON_HPP
#define LIST_COMMON_HPP

#include <cstddef>
#include <type_traits>

// Circular doubly linked list node, embedded inside your own struct. A head is a ListHead
// that is not inside any element. Not initialised by a constructor: call init(), as the
// kernel calls INIT_LIST_HEAD().
struct ListHead {
	ListHead *next = nullptr, *prev = nullptr;

	void init();                  // an empty list: next and prev point to *this
	bool empty() const;           // true if nothing is linked after this head
	void add(ListHead &n);        // insert n right after *this (stack order: LIFO)
	void add_tail(ListHead &n);   // insert n right before *this, i.e. at the end (FIFO)
	void del();                   // unlink *this from its list, then set next/prev to nullptr
};

// container_of(ptr, type, member): from a pointer to `member` inside a `type`, get back a
// pointer to the whole `type`. Same as the kernel macro. offsetof is only defined for
// standard-layout types, so the element type must be one (no virtual functions, ...).
#define container_of(ptr, type, member) \
	(reinterpret_cast<type *>(reinterpret_cast<char *>(ptr) - offsetof(type, member)))

// A typed view of a list whose elements are T, linked through the ListHead at byte offset
// Offset (use offsetof(T, member)). Lets you write: for (Task &t : List<Task, offsetof(Task, run)>(q))
template <typename T, std::size_t Offset>
class List {
	static_assert(std::is_standard_layout_v<T>, "container_of needs a standard-layout type");

public:
	explicit List(ListHead &head) : head_(head) {}

	static T *entry(ListHead *n) { return reinterpret_cast<T *>(reinterpret_cast<char *>(n) - Offset); }

	struct iterator {
		ListHead *pos;
		T &operator*() const { return *entry(pos); }
		T *operator->() const { return entry(pos); }
		iterator &operator++()
		{
			pos = pos->next;
			return *this;
		}
		bool operator!=(const iterator &o) const { return pos != o.pos; }
	};
	iterator begin() const { return { head_.next }; }
	iterator end() const { return { &head_ }; }

	// Like list_for_each_entry_safe: the next node is read BEFORE f runs, so f may del() the
	// element it is given. A range-for over the view would read pos->next after del().
	template <typename F>
	void for_each_safe(F f) const
	{
		for (ListHead *p = head_.next, *n = p->next; p != &head_; p = n, n = p->next)
			f(*entry(p));
	}

private:
	ListHead &head_;
};

#endif
