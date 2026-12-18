#include <string>

#include "check.h"
#include "list.hpp"

// One task can sit on two lists at once: that is the point of intrusive lists.
struct Task {
	int prio = 0;
	char name = '?';
	ListHead run; // on the run queue
	ListHead all; // on the list of every task
};

using RunQueue = List<Task, offsetof(Task, run)>;
using AllTasks = List<Task, offsetof(Task, all)>;

static std::size_t count(const ListHead &h)
{
	std::size_t n = 0;

	for (const ListHead *p = h.next; p && p != &h && n < 1000; p = p->next)
		n++;
	return n;
}

// Walk forward and check that every next->prev points back.
static bool consistent(const ListHead &h)
{
	const ListHead *p = &h;
	std::size_t steps = 0;

	do {
		if (!p->next || p->next->prev != p)
			return false;
		p = p->next;
	} while (p != &h && ++steps < 1000);
	return p == &h;
}

template <typename L>
static std::string names(ListHead &h)
{
	std::string s;

	if (consistent(h))
		for (Task &t : L(h))
			s += t.name;
	return s;
}

TEST(empty_list)
{
	ListHead h;

	h.init();
	CHECK(h.next == &h && h.prev == &h);
	CHECK(h.empty());
	CHECK(consistent(h));
}

TEST(add_tail_is_fifo_add_is_lifo)
{
	Task t[3];
	ListHead q, s;

	q.init();
	s.init();
	for (int i = 0; i < 3; i++) {
		t[i].name = (char)('a' + i);
		q.add_tail(t[i].run);
		s.add(t[i].all);
	}
	CHECK(!q.empty());
	CHECK(consistent(q) && consistent(s));
	CHECK_EQ(count(q), 3);
	CHECK(names<RunQueue>(q) == "abc");
	CHECK(names<AllTasks>(s) == "cba");
}

TEST(container_of_recovers_the_struct)
{
	Task t;

	t.prio = 5;
	CHECK(container_of(&t.run, Task, run) == &t);
	CHECK(container_of(&t.all, Task, all) == &t);
	CHECK(AllTasks::entry(&t.all)->prio == 5);
}

TEST(del_unlinks_and_poisons)
{
	Task t[3];
	ListHead q;

	q.init();
	for (int i = 0; i < 3; i++) {
		t[i].name = (char)('a' + i);
		q.add_tail(t[i].run);
	}
	if (!consistent(q)) {
		CHECK(consistent(q));
		return;
	}
	t[1].run.del();
	CHECK(t[1].run.next == nullptr && t[1].run.prev == nullptr);
	CHECK(consistent(q));
	CHECK_EQ(count(q), 2);
	CHECK(names<RunQueue>(q) == "ac");

	t[0].run.del();
	t[2].run.del();
	CHECK(q.empty());
}

// Insert keeping the run queue sorted by prio; equal prios keep arrival order.
static void enqueue_sorted(Task &t, ListHead &q)
{
	for (Task &pos : RunQueue(q)) {
		if (pos.prio > t.prio) {
			pos.run.add_tail(t.run); // "before pos"
			return;
		}
	}
	q.add_tail(t.run);
}

TEST(sorted_insert_and_safe_removal)
{
	static const int prios[] = { 3, 1, 2, 1, 3, 0 };
	Task t[6];
	ListHead q, all;

	q.init();
	all.init();
	for (int i = 0; i < 6; i++) {
		t[i].prio = prios[i];
		t[i].name = (char)('a' + i);
		all.add_tail(t[i].all);
	}
	if (!consistent(all)) {
		CHECK(consistent(all));
		return;
	}
	for (Task &pos : AllTasks(all))
		enqueue_sorted(pos, q);
	CHECK(consistent(q));
	CHECK(names<RunQueue>(q) == "fbdcae"); // prio 0: f; 1: b d; 2: c; 3: a e

	// Remove every prio-1 task while iterating: needs the safe variant.
	if (consistent(q))
		RunQueue(q).for_each_safe([](Task &pos) {
			if (pos.prio == 1)
				pos.run.del();
		});
	CHECK_EQ(count(q), 4);
	CHECK_EQ(count(all), 6); // the other list is untouched
	CHECK(consistent(q) && consistent(all));
}

int main()
{
	RUN(empty_list);
	RUN(add_tail_is_fifo_add_is_lifo);
	RUN(container_of_recovers_the_struct);
	RUN(del_unlinks_and_poisons);
	RUN(sorted_insert_and_safe_removal);
	return check_summary();
}
