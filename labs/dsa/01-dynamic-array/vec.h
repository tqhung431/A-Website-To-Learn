#ifndef VEC_H
#define VEC_H

#include <stddef.h>
#include <stdint.h>

/* A growable array of int32_t. Zero-initialised (or vec_init) means empty. */
struct vec {
	int32_t *data;
	size_t len;      /* number of elements in use */
	size_t cap;      /* number of elements allocated */
	size_t reallocs; /* how many times the buffer was (re)allocated: for the tests */
};

void vec_init(struct vec *v);
void vec_free(struct vec *v);

/* Make room for at least `cap` elements. 0 on success, -ENOMEM on failure
 * (including when cap * sizeof(int32_t) would overflow). On failure v is unchanged. */
int vec_reserve(struct vec *v, size_t cap);

/* Append x. Grows the capacity geometrically (x2, starting at 4). 0 or -ENOMEM. */
int vec_push(struct vec *v, int32_t x);

/* Remove the last element into *out. 0, or -ENOENT if empty. */
int vec_pop(struct vec *v, int32_t *out);

/* Pointer to element i, or NULL if i >= len. */
int32_t *vec_at(const struct vec *v, size_t i);

/* Insert x before index i (0 <= i <= len), shifting the tail right. 0, -EINVAL or -ENOMEM. */
int vec_insert(struct vec *v, size_t i, int32_t x);

/* Remove element i into *out (out may be NULL), shifting the tail left. 0 or -EINVAL. */
int vec_remove(struct vec *v, size_t i, int32_t *out);

#endif
