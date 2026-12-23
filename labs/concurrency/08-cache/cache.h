/*
 * cache.h — Lab 8.1 (capstone): a concurrent read-through cache with single-flight loads.
 *
 * cache_get(key) returns the cached value, or calls the loader (a slow database query, an
 * HTTP call, a file read) and caches the result. Three rules make it a good cache under
 * load, and each one is a test:
 *
 *   1. Single flight: if 16 threads ask for the same missing key at once, the loader runs
 *      ONCE; the other 15 wait for that result instead of stampeding the database.
 *   2. The loader runs OUTSIDE every lock: a slow load of one key must not block other
 *      keys, not even keys in the same shard.
 *   3. A failed load is not cached: the caller gets -1, and the next request (or a thread
 *      that was waiting) tries again.
 *
 * The table is split in CACHE_SHARDS shards (key % CACHE_SHARDS), each with its own mutex,
 * condition variable and linked list, so threads working on different shards never touch
 * the same lock. You write cache_get in cache.c; the list helpers are given.
 */
#ifndef CACHE_H
#define CACHE_H

#include <pthread.h>
#include <stdint.h>

#define CACHE_SHARDS 8

/* Load key into *value: 0, or -1 on failure. Called with NO lock held, from any thread. */
typedef int (*loader_fn)(void *ctx, uint64_t key, long *value);

enum entry_state { LOADING, READY };

struct entry {
	uint64_t key;
	long value;             /* valid when state == READY */
	enum entry_state state;
	struct entry *next;
};

struct shard {
	pthread_mutex_t m;      /* protects the list and every entry in it */
	pthread_cond_t loaded;  /* broadcast when a load in this shard finishes or fails */
	struct entry *head;
};

struct cache {
	struct shard shard[CACHE_SHARDS];
	loader_fn load;
	void *ctx;
};

void cache_init(struct cache *c, loader_fn load, void *ctx); /* given */
void cache_destroy(struct cache *c);                           /* given */

/* The value for key: 0 and *value set, or -1 if the load failed. */
int cache_get(struct cache *c, uint64_t key, long *value);

/* Given helpers, for cache_get. Call them with the shard's mutex held. */
struct entry *shard_find(struct shard *s, uint64_t key);    /* NULL if absent */
struct entry *shard_insert(struct shard *s, uint64_t key);  /* a new LOADING entry */
void shard_remove(struct shard *s, struct entry *e);        /* unlink and free */

#endif /* CACHE_H */
