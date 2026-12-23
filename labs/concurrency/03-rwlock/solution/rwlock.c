/*
 * rwlock.c — Lab 3.1, reference solution: writer-preferring reader-writer lock.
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
	pthread_mutex_lock(&rw->m);
	while (rw->writer || rw->waiting_writers > 0)
		pthread_cond_wait(&rw->readers_ok, &rw->m);
	rw->readers++;
	pthread_mutex_unlock(&rw->m);
}

void rw_rdunlock(struct rwlock *rw)
{
	pthread_mutex_lock(&rw->m);
	if (--rw->readers == 0)
		pthread_cond_signal(&rw->writer_ok);
	pthread_mutex_unlock(&rw->m);
}

void rw_wrlock(struct rwlock *rw)
{
	pthread_mutex_lock(&rw->m);
	rw->waiting_writers++;
	while (rw->writer || rw->readers > 0)
		pthread_cond_wait(&rw->writer_ok, &rw->m);
	rw->waiting_writers--;
	rw->writer = true;
	pthread_mutex_unlock(&rw->m);
}

void rw_wrunlock(struct rwlock *rw)
{
	pthread_mutex_lock(&rw->m);
	rw->writer = false;
	if (rw->waiting_writers > 0)
		pthread_cond_signal(&rw->writer_ok);
	else
		pthread_cond_broadcast(&rw->readers_ok);
	pthread_mutex_unlock(&rw->m);
}
