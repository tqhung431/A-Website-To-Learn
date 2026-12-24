/*
 * Tests for Lab 5.1, under ThreadSanitizer (make). The spinlock protects a PLAIN counter:
 * if lock/unlock do not create "happens-before" (missing acquire or release), TSan reports
 * a data race even when the count comes out right. Only the main thread calls CHECK.
 */
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <time.h>

#include "check.h"
#include "spinseq.h"
#include "watchdog.h"

static void sleep_ms(long ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

TEST(trylock_in_one_thread)
{
	struct spinlock s;

	spin_init(&s);
	CHECK(spin_trylock(&s));
	CHECK(!spin_trylock(&s)); /* already held */
	spin_unlock(&s);
	CHECK(spin_trylock(&s));
	spin_unlock(&s);
	spin_lock(&s);
	CHECK(!spin_trylock(&s));
	spin_unlock(&s);
}

struct shared {
	struct spinlock lock;
	long counter; /* plain: protected by lock */
};

static void *add_many(void *arg)
{
	struct shared *sh = arg;
	for (int i = 0; i < 50000; i++) {
		spin_lock(&sh->lock);
		sh->counter++;
		spin_unlock(&sh->lock);
	}
	return NULL;
}

TEST(spinlock_protects_a_plain_counter)
{
	struct shared sh = { .counter = 0 };
	pthread_t t[4];

	spin_init(&sh.lock);
	for (int i = 0; i < 4; i++)
		pthread_create(&t[i], NULL, add_many, &sh);
	for (int i = 0; i < 4; i++)
		pthread_join(t[i], NULL);
	CHECK_EQ(sh.counter, 200000);
}

struct waiter {
	struct spinlock *s;
	atomic_int done;
};

static void *lock_once(void *arg)
{
	struct waiter *w = arg;
	spin_lock(w->s);
	atomic_store(&w->done, 1);
	spin_unlock(w->s);
	return NULL;
}

TEST(lock_waits_while_held)
{
	struct spinlock s;
	pthread_t t;

	spin_init(&s);
	spin_lock(&s);
	struct waiter w = { &s, 0 };
	pthread_create(&t, NULL, lock_once, &w);
	sleep_ms(100);
	CHECK_EQ(atomic_load(&w.done), 0);
	spin_unlock(&s);
	pthread_join(t, NULL);
	CHECK_EQ(atomic_load(&w.done), 1);
}

TEST(seqlock_in_one_thread)
{
	struct seqpair p;
	long x = 1, y = 1;

	seq_init(&p);
	seq_write(&p, 3, -3);
	CHECK_EQ(atomic_load(&p.seq), 2); /* one write: odd, then even again */
	CHECK_EQ(seq_read(&p, &x, &y), 0);
	CHECK_EQ(x, 3);
	CHECK_EQ(y, -3);
	seq_write(&p, 4, -4);
	CHECK_EQ(atomic_load(&p.seq), 4);
}

/* One writer stores (i, -i) for growing i; readers must never see a mixed pair, and the x
 * one reader sees must never go backwards. */
struct seq_test {
	struct seqpair p;
	atomic_int writer_done;
	atomic_int reading; /* readers that have done their first read */
	pthread_barrier_t start; /* 3 readers + the writer start together */
};

struct seq_reader {
	struct seq_test *st;
	long reads, torn, backwards;
	unsigned long retries;
};

static void *seq_writer(void *arg)
{
	struct seq_test *st = arg;
	pthread_barrier_wait(&st->start);
	while (atomic_load(&st->reading) < 3) /* a slow machine may not have run them yet */
		sched_yield();
	for (long i = 1; i <= 200000; i++)
		seq_write(&st->p, i, -i);
	atomic_store(&st->writer_done, 1);
	return NULL;
}

static void *seq_reader(void *arg)
{
	struct seq_reader *r = arg;
	long last = 0;
	pthread_barrier_wait(&r->st->start);
	while (!atomic_load(&r->st->writer_done)) {
		long x, y;
		r->retries += seq_read(&r->st->p, &x, &y);
		if (r->reads++ == 0)
			atomic_fetch_add(&r->st->reading, 1);
		if (x + y != 0)
			r->torn++;
		if (x < last)
			r->backwards++;
		last = x;
	}
	return NULL;
}

TEST(seqlock_readers_never_see_a_torn_pair)
{
	static struct seq_test st;
	pthread_t w, rt[3];
	struct seq_reader r[3] = { 0 };
	long reads = 0, torn = 0, backwards = 0;

	seq_init(&st.p);
	atomic_store(&st.writer_done, 0);
	atomic_store(&st.reading, 0);
	pthread_barrier_init(&st.start, NULL, 4);
	for (int i = 0; i < 3; i++) {
		r[i].st = &st;
		pthread_create(&rt[i], NULL, seq_reader, &r[i]);
	}
	pthread_create(&w, NULL, seq_writer, &st);
	pthread_join(w, NULL);
	for (int i = 0; i < 3; i++) {
		pthread_join(rt[i], NULL);
		reads += r[i].reads;
		torn += r[i].torn;
		backwards += r[i].backwards;
	}
	pthread_barrier_destroy(&st.start);
	CHECK(reads > 0);
	CHECK_EQ(torn, 0);
	CHECK_EQ(backwards, 0);
	CHECK_EQ(atomic_load(&st.p.seq), 400000);
	long x, y;
	seq_read(&st.p, &x, &y);
	CHECK_EQ(x, 200000);
}

int main(void)
{
	watchdog(60);
	RUN(trylock_in_one_thread);
	RUN(spinlock_protects_a_plain_counter);
	RUN(lock_waits_while_held);
	RUN(seqlock_in_one_thread);
	RUN(seqlock_readers_never_see_a_torn_pair);
	return check_summary();
}
