/*
 * Tests for Lab 3.1, under ThreadSanitizer (make). "Does it wait?" is checked by giving a
 * thread 100 ms and looking at a flag it sets once its call returns. Only the main thread
 * calls CHECK.
 */
#include <stdatomic.h>
#include <stdint.h>
#include <time.h>

#include "check.h"
#include "rwlock.h"
#include "watchdog.h"

static void sleep_ms(long ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

TEST(one_thread_lock_and_unlock)
{
	struct rwlock rw;

	rw_init(&rw);
	rw_rdlock(&rw);
	CHECK_EQ(rw.readers, 1);
	rw_rdunlock(&rw);
	CHECK_EQ(rw.readers, 0);
	rw_wrlock(&rw);
	CHECK(rw.writer);
	rw_wrunlock(&rw);
	CHECK(!rw.writer);
	CHECK_EQ(rw.waiting_writers, 0);
	rw_destroy(&rw);
}

/* Four readers must be inside together: each waits at a barrier while holding the lock.
 * If readers exclude each other, the barrier never opens and the watchdog fires. */
struct share {
	struct rwlock *rw;
	pthread_barrier_t *inside;
};

static void *read_and_meet(void *arg)
{
	struct share *s = arg;
	rw_rdlock(s->rw);
	pthread_barrier_wait(s->inside);
	rw_rdunlock(s->rw);
	return NULL;
}

TEST(readers_share_the_lock)
{
	struct rwlock rw;
	pthread_barrier_t inside;
	pthread_t t[4];

	rw_init(&rw);
	pthread_barrier_init(&inside, NULL, 4);
	struct share s = { &rw, &inside };
	for (int i = 0; i < 4; i++)
		pthread_create(&t[i], NULL, read_and_meet, &s);
	for (int i = 0; i < 4; i++)
		pthread_join(t[i], NULL);
	CHECK_EQ(rw.readers, 0);
	pthread_barrier_destroy(&inside);
	rw_destroy(&rw);
}

/* A writer holds the lock while three readers queue up. When it unlocks, all three must get
 * in TOGETHER (they meet at a barrier inside): waking only one would leave two asleep. */
TEST(writer_unlock_wakes_every_waiting_reader)
{
	struct rwlock rw;
	pthread_barrier_t inside;
	pthread_t t[3];

	rw_init(&rw);
	pthread_barrier_init(&inside, NULL, 3);
	struct share s = { &rw, &inside };
	rw_wrlock(&rw);
	for (int i = 0; i < 3; i++)
		pthread_create(&t[i], NULL, read_and_meet, &s);
	sleep_ms(100); /* all three are waiting now */
	rw_wrunlock(&rw);
	for (int i = 0; i < 3; i++)
		pthread_join(t[i], NULL);
	CHECK_EQ(rw.readers, 0);
	pthread_barrier_destroy(&inside);
	rw_destroy(&rw);
}

struct call {
	struct rwlock *rw;
	atomic_int *order; /* a shared ticket counter: who finished first */
	int ticket;
	atomic_int done;
};

static void *take_read(void *arg)
{
	struct call *c = arg;
	rw_rdlock(c->rw);
	c->ticket = atomic_fetch_add(c->order, 1);
	atomic_store(&c->done, 1);
	rw_rdunlock(c->rw);
	return NULL;
}

static void *take_write(void *arg)
{
	struct call *c = arg;
	rw_wrlock(c->rw);
	c->ticket = atomic_fetch_add(c->order, 1);
	atomic_store(&c->done, 1);
	rw_wrunlock(c->rw);
	return NULL;
}

TEST(writer_waits_for_readers_and_readers_for_writer)
{
	struct rwlock rw;
	atomic_int order = 0;
	pthread_t t;

	rw_init(&rw);
	rw_rdlock(&rw); /* main is a reader: a writer must wait */
	struct call w = { &rw, &order, -1, 0 };
	pthread_create(&t, NULL, take_write, &w);
	sleep_ms(100);
	CHECK_EQ(atomic_load(&w.done), 0);
	rw_rdunlock(&rw);
	pthread_join(t, NULL);
	CHECK_EQ(atomic_load(&w.done), 1);

	rw_wrlock(&rw); /* main is the writer: a reader must wait */
	struct call r = { &rw, &order, -1, 0 };
	pthread_create(&t, NULL, take_read, &r);
	sleep_ms(100);
	CHECK_EQ(atomic_load(&r.done), 0);
	rw_wrunlock(&rw);
	pthread_join(t, NULL);
	CHECK_EQ(atomic_load(&r.done), 1);
	rw_destroy(&rw);
}

/* Main holds a read lock. A writer arrives and waits. Then a NEW reader arrives: with writer
 * priority it must wait behind the writer, not slip in next to main. */
TEST(waiting_writer_blocks_new_readers)
{
	struct rwlock rw;
	atomic_int order = 0;
	pthread_t tw, tr;

	rw_init(&rw);
	rw_rdlock(&rw);
	struct call w = { &rw, &order, -1, 0 };
	pthread_create(&tw, NULL, take_write, &w);
	sleep_ms(100); /* the writer is now waiting */
	struct call r = { &rw, &order, -1, 0 };
	pthread_create(&tr, NULL, take_read, &r);
	sleep_ms(100);
	CHECK_EQ(atomic_load(&r.done), 0); /* the new reader did not get in */
	CHECK_EQ(atomic_load(&w.done), 0);
	rw_rdunlock(&rw);
	pthread_join(tw, NULL);
	pthread_join(tr, NULL);
	CHECK_EQ(w.ticket, 0); /* writer first */
	CHECK_EQ(r.ticket, 1); /* then the reader */
	rw_destroy(&rw);
}

/* A config table: writers replace both fields; a reader must never see a half-written one. */
struct config {
	struct rwlock rw;
	uint64_t version;  /* protected by rw */
	uint64_t checksum; /* always version * 31 + 7 */
};

struct cfg_reader {
	struct config *c;
	long reads, bad;
};

static void *read_config(void *arg)
{
	struct cfg_reader *r = arg;
	for (int i = 0; i < 20000; i++) {
		rw_rdlock(&r->c->rw);
		if (r->c->checksum != r->c->version * 31 + 7)
			r->bad++;
		rw_rdunlock(&r->c->rw);
		r->reads++;
	}
	return NULL;
}

static void *write_config(void *arg)
{
	struct config *c = arg;
	for (int i = 0; i < 2000; i++) {
		rw_wrlock(&c->rw);
		c->version++;
		c->checksum = c->version * 31 + 7;
		rw_wrunlock(&c->rw);
	}
	return NULL;
}

TEST(config_readers_never_see_half_an_update)
{
	struct config c = { .version = 0, .checksum = 7 };
	pthread_t rt[6], wt[2];
	struct cfg_reader r[6] = { 0 };
	long bad = 0;

	rw_init(&c.rw);
	for (int i = 0; i < 6; i++) {
		r[i].c = &c;
		pthread_create(&rt[i], NULL, read_config, &r[i]);
	}
	for (int i = 0; i < 2; i++)
		pthread_create(&wt[i], NULL, write_config, &c);
	for (int i = 0; i < 2; i++)
		pthread_join(wt[i], NULL);
	for (int i = 0; i < 6; i++) {
		pthread_join(rt[i], NULL);
		bad += r[i].bad;
	}
	CHECK_EQ(bad, 0);
	CHECK_EQ(c.version, 4000);
	CHECK_EQ(c.checksum, 4000 * 31 + 7);
	rw_destroy(&c.rw);
}

int main(void)
{
	watchdog(60);
	RUN(one_thread_lock_and_unlock);
	RUN(readers_share_the_lock);
	RUN(writer_waits_for_readers_and_readers_for_writer);
	RUN(waiting_writer_blocks_new_readers);
	RUN(writer_unlock_wakes_every_waiting_reader);
	RUN(config_readers_never_see_half_an_update);
	return check_summary();
}
