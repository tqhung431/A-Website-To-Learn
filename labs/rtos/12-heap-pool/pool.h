/* pool.h — Lab 6.1: a fixed-block memory pool (no fragmentation, O(1), bounded). */
#ifndef POOL_H
#define POOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pool {
	void *free_list;    /* first free block; each free block holds a pointer to the next */
	uint8_t *start;     /* the storage given to pool_init */
	uint8_t *end;       /* one past its last byte */
	size_t block_size;
	size_t free_count;
};

/* storage: count * block_size bytes, 8-byte aligned; block_size: a multiple of 8. */
void pool_init(struct pool *p, void *storage, size_t block_size, size_t count);
void *pool_alloc(struct pool *p);           /* NULL when every block is in use */
bool pool_free(struct pool *p, void *block); /* false (and nothing changes) if block is not one of ours */
size_t pool_free_count(const struct pool *p);

#endif /* POOL_H */
