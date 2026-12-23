/*
 * rwlock.h — Lab 3.1: a reader-writer lock built from one mutex and two condition variables.
 *
 * Many readers may hold the lock at once; a writer holds it alone. Writers have priority:
 * once a writer is waiting, new readers wait too, so a steady stream of readers cannot
 * starve a writer. You write the four lock functions in rwlock.c.
 */
#ifndef RWLOCK_H
#define RWLOCK_H

#include <pthread.h>
#include <stdbool.h>

struct rwlock {
	pthread_mutex_t m;          /* protects the four fields below */
	pthread_cond_t readers_ok;  /* readers wait here */
	pthread_cond_t writer_ok;   /* writers wait here */
	int readers;                /* readers holding the lock now */
	int waiting_writers;        /* writers blocked in rw_wrlock */
	bool writer;                /* a writer holds the lock now */
};

/* Given. */
void rw_init(struct rwlock *rw);
void rw_destroy(struct rwlock *rw);

/* Shared lock: wait while a writer holds the lock OR a writer is waiting. */
void rw_rdlock(struct rwlock *rw);
void rw_rdunlock(struct rwlock *rw);

/* Exclusive lock: wait while a writer or any reader holds the lock. */
void rw_wrlock(struct rwlock *rw);
void rw_wrunlock(struct rwlock *rw);

#endif /* RWLOCK_H */
