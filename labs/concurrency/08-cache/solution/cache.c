/*
 * cache.c — Lab 8.1, reference solution.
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
	struct shard *s = &c->shard[key % CACHE_SHARDS];

	pthread_mutex_lock(&s->m);
	for (;;) {
		struct entry *e = shard_find(s, key);
		if (!e) {
			long v;
			e = shard_insert(s, key);
			pthread_mutex_unlock(&s->m);
			int rc = c->load(c->ctx, key, &v); /* no lock held */
			pthread_mutex_lock(&s->m);
			if (rc == 0) {
				e->value = v;
				e->state = READY;
				*value = v;
			} else {
				shard_remove(s, e);
			}
			pthread_cond_broadcast(&s->loaded);
			pthread_mutex_unlock(&s->m);
			return rc == 0 ? 0 : -1;
		}
		if (e->state == READY) {
			*value = e->value;
			pthread_mutex_unlock(&s->m);
			return 0;
		}
		pthread_cond_wait(&s->loaded, &s->m); /* then look the key up again */
	}
}
