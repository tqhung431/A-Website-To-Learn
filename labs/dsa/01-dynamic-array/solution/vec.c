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
	int32_t *p;

	if (cap <= v->cap)
		return 0;
	if (cap > SIZE_MAX / sizeof(*v->data)) /* cap * 4 would wrap around */
		return -ENOMEM;
	p = realloc(v->data, cap * sizeof(*v->data));
	if (!p)
		return -ENOMEM; /* v->data is still valid and still owned by v */
	v->data = p;
	v->cap = cap;
	v->reallocs++;
	return 0;
}

int vec_push(struct vec *v, int32_t x)
{
	if (v->len == v->cap) {
		size_t want = v->cap ? 2 * v->cap : 4;
		int err;

		if (want < v->cap) /* doubling overflowed */
			return -ENOMEM;
		err = vec_reserve(v, want);
		if (err)
			return err;
	}
	v->data[v->len++] = x;
	return 0;
}

int vec_pop(struct vec *v, int32_t *out)
{
	if (v->len == 0)
		return -ENOENT;
	*out = v->data[--v->len];
	return 0;
}

int vec_insert(struct vec *v, size_t i, int32_t x)
{
	if (i > v->len)
		return -EINVAL;
	if (v->len == v->cap) {
		int err = vec_reserve(v, v->cap ? 2 * v->cap : 4);

		if (err)
			return err;
	}
	memmove(&v->data[i + 1], &v->data[i], (v->len - i) * sizeof(*v->data));
	v->data[i] = x;
	v->len++;
	return 0;
}

int vec_remove(struct vec *v, size_t i, int32_t *out)
{
	if (i >= v->len)
		return -EINVAL;
	if (out)
		*out = v->data[i];
	memmove(&v->data[i], &v->data[i + 1], (v->len - i - 1) * sizeof(*v->data));
	v->len--;
	return 0;
}
