#include "FreeRTOS.h"
#include "task.h"

#include "pool.h"

/*
 * TODO (Lab 6.1). A free list threaded through the free blocks themselves:
 *
 * - pool_init: link every block into free_list (block i points to block i + 1, the last
 *   to NULL); remember start, end, block_size; free_count = count.
 * - pool_alloc: pop the first block of free_list (NULL if empty).
 * - pool_free: refuse a pointer outside [start, end) or not on a block boundary; else push
 *   it on free_list.
 * - Several tasks share a pool: wrap alloc and free in taskENTER_CRITICAL/EXIT_CRITICAL.
 */
void pool_init(struct pool *p, void *storage, size_t block_size, size_t count)
{
	(void)p;
	(void)storage;
	(void)block_size;
	(void)count;
}

void *pool_alloc(struct pool *p)
{
	(void)p;
	return NULL;
}

bool pool_free(struct pool *p, void *block)
{
	(void)p;
	(void)block;
	return false;
}

size_t pool_free_count(const struct pool *p)
{
	return p->free_count;
}
