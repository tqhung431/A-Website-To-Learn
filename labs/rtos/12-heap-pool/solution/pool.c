#include "FreeRTOS.h"
#include "task.h"

#include "pool.h"

void pool_init(struct pool *p, void *storage, size_t block_size, size_t count)
{
	uint8_t *b = storage;

	p->start = b;
	p->end = b + block_size * count;
	p->block_size = block_size;
	p->free_count = count;
	p->free_list = count ? b : NULL;
	for (size_t i = 0; i < count; i++) {
		void **link = (void **)(b + i * block_size);

		*link = i + 1 < count ? b + (i + 1) * block_size : NULL;
	}
}

void *pool_alloc(struct pool *p)
{
	void *block;

	taskENTER_CRITICAL();
	block = p->free_list;
	if (block) {
		p->free_list = *(void **)block;
		p->free_count--;
	}
	taskEXIT_CRITICAL();
	return block;
}

bool pool_free(struct pool *p, void *block)
{
	uint8_t *b = block;

	if (b < p->start || b >= p->end || (size_t)(b - p->start) % p->block_size != 0)
		return false;
	taskENTER_CRITICAL();
	*(void **)block = p->free_list;
	p->free_list = block;
	p->free_count++;
	taskEXIT_CRITICAL();
	return true;
}

size_t pool_free_count(const struct pool *p)
{
	return p->free_count;
}
