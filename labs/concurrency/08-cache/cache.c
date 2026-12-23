/*
 * cache.c — Lab 8.1. The starter caches nothing: it calls the loader on every request.
 * Write cache_get (see the TODO). Everything above it is given.
 */
#include <stdlib.h>

#include "cache.h"

void cache_init(struct cache *c, loader_fn load, void *ctx)
{
	for (int i = 0; i < CACHE_SHARDS; i++) {
		pthread_mutex_init(&c->shard[i].m, NULL);
		pthread_cond_init(&c->shard[i].loaded, NULL);
		c->shard[i].head = NULL;
	}
	c->load = load;
	c->ctx = ctx;
}

void cache_destroy(struct cache *c)
{
	for (int i = 0; i < CACHE_SHARDS; i++) {
		struct shard *s = &c->shard[i];
		while (s->head)
			shard_remove(s, s->head);
		pthread_cond_destroy(&s->loaded);
		pthread_mutex_destroy(&s->m);
	}
}

struct entry *shard_find(struct shard *s, uint64_t key)
{
	for (struct entry *e = s->head; e; e = e->next)
		if (e->key == key)
			return e;
	return NULL;
}

struct entry *shard_insert(struct shard *s, uint64_t key)
{
	struct entry *e = malloc(sizeof *e);
	if (!e)
		abort();
	*e = (struct entry){ .key = key, .state = LOADING, .next = s->head };
	s->head = e;
	return e;
}

void shard_remove(struct shard *s, struct entry *e)
{
	struct entry **p = &s->head;
	while (*p != e)
		p = &(*p)->next;
	*p = e->next;
	free(e);
}


int cache_get(struct cache *c, uint64_t key, long *value)
{
	/*
	 * TODO. s = &c->shard[key % CACHE_SHARDS]; lock s->m; then loop:
	 *
	 *   e = shard_find(s, key)
	 *   no entry       -> e = shard_insert(s, key)   (LOADING: "I am loading this key")
	 *                     UNLOCK, rc = c->load(c->ctx, key, &v), LOCK again
	 *                     ok:     e->value = v, e->state = READY
	 *                     failed: shard_remove(s, e)  (so the next request tries again)
	 *                     broadcast s->loaded (every waiter of this shard re-checks), unlock,
	 *                     return 0 with *value = v, or -1
	 *   READY          -> *value = e->value, unlock, return 0
	 *   LOADING        -> pthread_cond_wait(&s->loaded, &s->m), and go round the loop
	 *                     again: look the key up AGAIN, the entry may have been removed
	 *                     (and freed!) by a failed load while you slept.
	 *
	 * The entry pointer e of the loading thread stays valid while it is unlocked: only
	 * the thread that inserted a LOADING entry may remove it.
	 */
	return c->load(c->ctx, key, value);
}
