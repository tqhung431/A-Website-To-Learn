/*
 * lfstack.c — Lab 6.1, reference solution: Treiber stack with a tagged head.
 */
#include <stdlib.h>

#include "lfstack.h"

void (*lfs_pop_hook)(void);

int lfs_init(struct lfstack *s, uint32_t n)
{
	s->next = malloc((n ? n : 1) * sizeof s->next[0]);
	if (!s->next)
		return -1;
	for (uint32_t i = 0; i < n; i++)
		atomic_init(&s->next[i], LFS_EMPTY);
	atomic_init(&s->head, lfs_pack(0, LFS_EMPTY));
	s->n = n;
	return 0;
}

void lfs_destroy(struct lfstack *s)
{
	free((void *)s->next);
	s->next = NULL;
}


void lfs_push(struct lfstack *s, uint32_t idx)
{
	uint64_t old = atomic_load_explicit(&s->head, memory_order_relaxed);
	uint64_t new;

	do {
		atomic_store_explicit(&s->next[idx], lfs_index(old), memory_order_relaxed);
		new = lfs_pack(lfs_tag(old) + 1, idx);
	} while (!atomic_compare_exchange_weak_explicit(&s->head, &old, new, memory_order_release,
							memory_order_relaxed));
}

uint32_t lfs_pop(struct lfstack *s)
{
	uint64_t old = atomic_load_explicit(&s->head, memory_order_acquire);

	for (;;) {
		uint32_t top = lfs_index(old);
		if (top == LFS_EMPTY)
			return LFS_EMPTY;
		uint32_t nxt = atomic_load_explicit(&s->next[top], memory_order_relaxed);
		LFS_HOOK();
		if (atomic_compare_exchange_weak_explicit(&s->head, &old, lfs_pack(lfs_tag(old) + 1, nxt),
							  memory_order_acquire, memory_order_acquire))
			return top;
	}
}
