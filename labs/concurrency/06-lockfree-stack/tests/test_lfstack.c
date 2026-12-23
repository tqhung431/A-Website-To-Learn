/*
 * Tests for Lab 6.1, under ThreadSanitizer (make). Everything shared is atomic, so TSan has
 * no data race to report here: the tests themselves must catch lost or duplicated nodes.
 * Only the main thread calls CHECK.
 */
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>

#include "check.h"
#include "lfstack.h"
#include "watchdog.h"

TEST(lifo_in_one_thread)
{
	struct lfstack s;

	CHECK_EQ(lfs_init(&s, 4), 0);
	CHECK_EQ(lfs_pop(&s), LFS_EMPTY);
	lfs_push(&s, 2);
	lfs_push(&s, 0);
	lfs_push(&s, 3);
	CHECK_EQ(lfs_pop(&s), 3);
	CHECK_EQ(lfs_pop(&s), 0);
	lfs_push(&s, 1);
	CHECK_EQ(lfs_pop(&s), 1);
	CHECK_EQ(lfs_pop(&s), 2);
	CHECK_EQ(lfs_pop(&s), LFS_EMPTY);
	lfs_destroy(&s);
}

TEST(every_change_bumps_the_tag)
{
	struct lfstack s;

	lfs_init(&s, 2);
	uint32_t t0 = lfs_tag(atomic_load(&s.head));
	lfs_push(&s, 0);
	lfs_pop(&s);
	CHECK(lfs_tag(atomic_load(&s.head)) != t0); /* same index (empty), different tag */
	lfs_destroy(&s);
}

/* --- ABA, replayed step by step ------------------------------------------------------
 * Stack: 0 -> 1 -> 2. Thread A starts lfs_pop: it reads top = 0 and next = 1, then the hook
 * pauses it before its CAS. Meanwhile main pops 0, pops 1 (main now OWNS node 1) and pushes
 * 0 back: the stack is 0 -> 2, the top index is 0 again. A resumes. Without a tag its CAS
 * sees the "same" head and installs 1 as the top: a node main owns is on the stack. */
static pthread_barrier_t aba_paused, aba_resume;
static atomic_int aba_hook_calls; /* attempts by thread A */
static _Thread_local int is_thread_a;

static void aba_hook(void)
{
	if (!is_thread_a)
		return; /* main's pops run straight through */
	if (atomic_fetch_add(&aba_hook_calls, 1) == 0) { /* pause A's first attempt only */
		pthread_barrier_wait(&aba_paused);
		pthread_barrier_wait(&aba_resume);
	}
}

static void *aba_popper(void *arg)
{
	struct lfstack *s = arg;
	uint32_t *got = malloc(sizeof *got);
	is_thread_a = 1;
	*got = lfs_pop(s);
	return got;
}

TEST(aba_does_not_corrupt_the_stack)
{
	struct lfstack s;
	pthread_t a;
	void *ret;

	lfs_init(&s, 3);
	lfs_push(&s, 2);
	lfs_push(&s, 1);
	lfs_push(&s, 0);
	pthread_barrier_init(&aba_paused, NULL, 2);
	pthread_barrier_init(&aba_resume, NULL, 2);
	atomic_store(&aba_hook_calls, 0);
	lfs_pop_hook = aba_hook;
	pthread_create(&a, NULL, aba_popper, &s);
	pthread_barrier_wait(&aba_paused); /* A is between reading next and its CAS */
	uint32_t m0 = lfs_pop(&s);
	uint32_t m1 = lfs_pop(&s);
	lfs_push(&s, m0);
	pthread_barrier_wait(&aba_resume);
	pthread_join(a, &ret);
	uint32_t a_got = *(uint32_t *)ret;
	free(ret);

	CHECK_EQ(m0, 0);
	CHECK_EQ(m1, 1);
	CHECK_EQ(a_got, 0);              /* A retried and popped the new top, node 0 */
	CHECK(atomic_load(&aba_hook_calls) >= 2); /* ... after its first CAS failed */
	CHECK_EQ(lfs_pop(&s), 2);        /* left: only node 2 (node 1 is main's) */
	CHECK_EQ(lfs_pop(&s), LFS_EMPTY);
	lfs_pop_hook = NULL;
	pthread_barrier_destroy(&aba_paused);
	pthread_barrier_destroy(&aba_resume);
	lfs_destroy(&s);
}

/* --- Stress: 64 nodes passed around by 4 threads ------------------------------------- */
#define NODES 64
static atomic_int owner[NODES]; /* 1 while some thread holds the node */

struct worker {
	struct lfstack *s;
	long pops, empty, doubles;
};

static void *churn(void *arg)
{
	struct worker *w = arg;
	for (int i = 0; i < 50000; i++) {
		uint32_t idx = lfs_pop(w->s);
		if (idx == LFS_EMPTY) {
			w->empty++;
			continue;
		}
		if (idx >= NODES || atomic_exchange(&owner[idx], 1) != 0) {
			w->doubles++; /* two threads popped the same node */
			continue;
		}
		w->pops++;
		atomic_store(&owner[idx], 0);
		lfs_push(w->s, idx);
	}
	return NULL;
}

TEST(stress_no_node_lost_or_duplicated)
{
	struct lfstack s;
	pthread_t t[4];
	struct worker w[4] = { 0 };
	long doubles = 0, pops = 0;
	int seen[NODES] = { 0 };

	lfs_init(&s, NODES);
	for (uint32_t i = 0; i < NODES; i++)
		lfs_push(&s, i);
	for (int i = 0; i < 4; i++) {
		w[i].s = &s;
		pthread_create(&t[i], NULL, churn, &w[i]);
	}
	for (int i = 0; i < 4; i++) {
		pthread_join(t[i], NULL);
		doubles += w[i].doubles;
		pops += w[i].pops;
	}
	CHECK_EQ(doubles, 0);
	CHECK(pops > 100000);
	int count = 0, bad = 0;
	for (uint32_t idx; (idx = lfs_pop(&s)) != LFS_EMPTY && count <= NODES; count++) {
		if (idx >= NODES || seen[idx]++)
			bad++;
	}
	CHECK_EQ(count, NODES); /* every node is back on the stack ... */
	CHECK_EQ(bad, 0);       /* ... exactly once */
	lfs_destroy(&s);
}

int main(void)
{
	watchdog(60);
	RUN(lifo_in_one_thread);
	RUN(every_change_bumps_the_tag);
	RUN(aba_does_not_corrupt_the_stack);
	RUN(stress_no_node_lost_or_duplicated);
	return check_summary();
}
