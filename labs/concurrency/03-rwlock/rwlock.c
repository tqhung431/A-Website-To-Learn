/*
 * rwlock.c — Lab 3.1. rw_init and rw_destroy are given; the four lock functions are empty:
 * they let every thread in, so readers and writers trample each other. Write them.
 */
#include "rwlock.h"

void rw_init(struct rwlock *rw)
{
	pthread_mutex_init(&rw->m, NULL);
	pthread_cond_init(&rw->readers_ok, NULL);
	pthread_cond_init(&rw->writer_ok, NULL);
	rw->readers = 0;
	rw->waiting_writers = 0;
	rw->writer = false;
}

void rw_destroy(struct rwlock *rw)
{
	pthread_cond_destroy(&rw->writer_ok);
	pthread_cond_destroy(&rw->readers_ok);
	pthread_mutex_destroy(&rw->m);
}


void rw_rdlock(struct rwlock *rw)
{
	/*
	 * TODO: lock m; WHILE (writer || waiting_writers > 0) wait on readers_ok;
	 * readers++; unlock m. Checking waiting_writers is what gives writers priority.
	 */
	(void)rw;
}

void rw_rdunlock(struct rwlock *rw)
{
	/*
	 * TODO: lock m; readers--; if that was the last reader, signal writer_ok (one writer
	 * can go now); unlock m.
	 */
	(void)rw;
}

void rw_wrlock(struct rwlock *rw)
{
	/*
	 * TODO: lock m; waiting_writers++; WHILE (writer || readers > 0) wait on writer_ok;
	 * waiting_writers--; writer = true; unlock m.
	 */
	(void)rw;
}

void rw_wrunlock(struct rwlock *rw)
{
	/*
	 * TODO: lock m; writer = false; if another writer is waiting, signal writer_ok;
	 * otherwise broadcast readers_ok (ALL waiting readers may go together); unlock m.
	 */
	(void)rw;
}
