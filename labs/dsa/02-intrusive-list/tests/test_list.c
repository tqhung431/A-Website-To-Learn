#include <string.h>

#include "check.h"
#include "list.h"

/* One task can sit on two lists at once: that is the point of intrusive lists. */
struct task {
	int prio;
	char name[8];
	struct list_head run; /* on the run queue */
	struct list_head all; /* on the list of every task */
};

static size_t count(const struct list_head *h)
{
	size_t n = 0;
	const struct list_head *p;

	for (p = h->next; p != h && n < 1000; p = p->next)
		n++;
	return n;
}

/* Walk forward and backward and check that both directions agree. */
static int consistent(const struct list_head *h)
{
	const struct list_head *p = h;
	size_t steps = 0;

	do {
		if (!p->next || p->next->prev != p)
			return 0;
		p = p->next;
	} while (p != h && ++steps < 1000);
	return p == h;
}

TEST(empty_list)
{
	LIST_HEAD(h);
	struct list_head h2 = { NULL, NULL };

	CHECK(list_empty(&h));
	INIT_LIST_HEAD(&h2);
	CHECK(h2.next == &h2 && h2.prev == &h2);
	CHECK(list_empty(&h2));
	CHECK(consistent(&h2));
}

TEST(add_tail_is_fifo_add_is_lifo)
{
	struct task t[3] = { { .name = "a" }, { .name = "b" }, { .name = "c" } };
	struct task *pos;
	LIST_HEAD(q);
	LIST_HEAD(s);
	char order[8] = "";

	for (int i = 0; i < 3; i++) {
		list_add_tail(&t[i].run, &q);
		list_add(&t[i].all, &s);
	}
	CHECK(!list_empty(&q));
	CHECK(consistent(&q) && consistent(&s));
	CHECK_EQ(count(&q), 3);

	if (consistent(&q)) {
		list_for_each_entry(pos, &q, run)
			strcat(order, pos->name);
	}
	CHECK(strcmp(order, "abc") == 0);

	order[0] = '\0';
	if (consistent(&s)) {
		list_for_each_entry(pos, &s, all)
			strcat(order, pos->name);
	}
	CHECK(strcmp(order, "cba") == 0);
}

TEST(container_of_recovers_the_struct)
{
	struct task t = { .prio = 5, .name = "x" };

	CHECK(container_of(&t.run, struct task, run) == &t);
	CHECK(container_of(&t.all, struct task, all) == &t);
	CHECK(list_entry(&t.all, struct task, all)->prio == 5);
}

TEST(del_unlinks_and_poisons)
{
	struct task t[3] = { { .name = "a" }, { .name = "b" }, { .name = "c" } };
	struct task *pos;
	LIST_HEAD(q);
	char order[8] = "";

	for (int i = 0; i < 3; i++)
		list_add_tail(&t[i].run, &q);
	if (!consistent(&q)) {
		CHECK(consistent(&q));
		return;
	}
	list_del(&t[1].run);
	CHECK(t[1].run.next == NULL && t[1].run.prev == NULL);
	CHECK(consistent(&q));
	CHECK_EQ(count(&q), 2);
	list_for_each_entry(pos, &q, run)
		strcat(order, pos->name);
	CHECK(strcmp(order, "ac") == 0);

	list_del(&t[0].run);
	list_del(&t[2].run);
	CHECK(list_empty(&q));
}

/* Insert keeping the run queue sorted by prio; equal prios keep arrival order. */
static void enqueue_sorted(struct task *t, struct list_head *q)
{
	struct task *pos;

	list_for_each_entry(pos, q, run) {
		if (pos->prio > t->prio) {
			list_add_tail(&t->run, &pos->run); /* "before pos" */
			return;
		}
	}
	list_add_tail(&t->run, q);
}

TEST(sorted_insert_and_safe_removal)
{
	static const int prios[] = { 3, 1, 2, 1, 3, 0 };
	struct task t[6];
	struct task *pos, *n;
	LIST_HEAD(q);
	LIST_HEAD(all);
	char order[16] = "";

	for (int i = 0; i < 6; i++) {
		t[i] = (struct task){ .prio = prios[i] };
		t[i].name[0] = (char)('a' + i);
		list_add_tail(&t[i].all, &all);
	}
	if (!consistent(&all)) {
		CHECK(consistent(&all));
		return;
	}
	list_for_each_entry(pos, &all, all)
		enqueue_sorted(pos, &q);
	CHECK(consistent(&q));
	list_for_each_entry(pos, &q, run)
		strcat(order, pos->name);
	CHECK(strcmp(order, "fbdcae") == 0); /* prio 0: f; 1: b d; 2: c; 3: a e */

	/* Remove every prio-1 task while iterating: needs the _safe variant. */
	list_for_each_entry_safe(pos, n, &q, run)
		if (pos->prio == 1)
			list_del(&pos->run);
	CHECK_EQ(count(&q), 4);
	CHECK_EQ(count(&all), 6); /* the other list is untouched */
	CHECK(consistent(&q) && consistent(&all));
}

int main(void)
{
	RUN(empty_list);
	RUN(add_tail_is_fifo_add_is_lifo);
	RUN(container_of_recovers_the_struct);
	RUN(del_unlinks_and_poisons);
	RUN(sorted_insert_and_safe_removal);
	return check_summary();
}
