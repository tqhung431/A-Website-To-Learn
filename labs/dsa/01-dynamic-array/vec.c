#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "vec.h"

void vec_init(struct vec *v)
{
	*v = (struct vec){ 0 };
}

void vec_free(struct vec *v)
{
	free(v->data);
	vec_init(v);
}

int32_t *vec_at(const struct vec *v, size_t i)
{
	return i < v->len ? &v->data[i] : NULL;
}

int vec_reserve(struct vec *v, size_t cap)
{
	/*
	 * TODO (Lab 1.1):
	 *  1. If cap <= v->cap there is nothing to do.
	 *  2. Reject sizes where cap * sizeof(*v->data) overflows size_t.
	 *  3. realloc() into a temporary pointer; on NULL return -ENOMEM and keep v intact.
	 *  4. Update data, cap and reallocs.
	 */
	(void)v;
	(void)cap;
	return -ENOSYS;
}

int vec_push(struct vec *v, int32_t x)
{
	/* TODO (Lab 1.1): grow to max(4, 2 * cap) when full, then append. */
	(void)v;
	(void)x;
	return -ENOSYS;
}

int vec_pop(struct vec *v, int32_t *out)
{
	/* TODO (Lab 1.1) */
	(void)v;
	(void)out;
	return -ENOSYS;
}

int vec_insert(struct vec *v, size_t i, int32_t x)
{
	/* TODO (Lab 1.1): validate i, make room, memmove the tail, store x. */
	(void)v;
	(void)i;
	(void)x;
	return -ENOSYS;
}

int vec_remove(struct vec *v, size_t i, int32_t *out)
{
	/* TODO (Lab 1.1) */
	(void)v;
	(void)i;
	(void)out;
	return -ENOSYS;
}
