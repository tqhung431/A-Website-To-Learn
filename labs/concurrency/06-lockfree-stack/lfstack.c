/*
 * lfstack.c — Lab 6.1. The starter works in ONE thread: it reads the head and then simply
 * stores a new one, so two threads can both "win", and it never changes the tag. Rewrite
 * lfs_push and lfs_pop with a CAS loop (see the TODOs).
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
	/*
	 * TODO:
	 *   old = load(head, relaxed)
	 *   do {
	 *       store(next[idx], lfs_index(old), relaxed)       the node points at the old top
	 *       new = lfs_pack(lfs_tag(old) + 1, idx)
	 *   } while (!atomic_compare_exchange_weak_explicit(&s->head, &old, new,
	 *                                                   memory_order_release,   success
	 *                                                   memory_order_relaxed)); failure
	 * Release on success: whoever pops idx sees next[idx] (and the node's contents).
	 * On failure the CAS writes the current head into old, so the loop just goes again.
	 */
	uint64_t old = atomic_load_explicit(&s->head, memory_order_relaxed);
	atomic_store_explicit(&s->next[idx], lfs_index(old), memory_order_relaxed);
	atomic_store_explicit(&s->head, lfs_pack(0, idx), memory_order_release);
}

uint32_t lfs_pop(struct lfstack *s)
{
	/*
	 * TODO:
	 *   old = load(head, acquire)
	 *   for (;;) {
	 *       top = lfs_index(old); if (top == LFS_EMPTY) return LFS_EMPTY
	 *       nxt = load(next[top], relaxed)      may be stale if top was popped meanwhile:
	 *                                           harmless, the tag makes the CAS fail then
	 *       LFS_HOOK();
	 *       if (CAS_weak(&head, &old, lfs_pack(lfs_tag(old) + 1, nxt), acquire, acquire))
	 *           return top
	 *   }
	 */
	uint64_t old = atomic_load_explicit(&s->head, memory_order_acquire);
	uint32_t top = lfs_index(old);
	if (top == LFS_EMPTY)
		return LFS_EMPTY;
	uint32_t nxt = atomic_load_explicit(&s->next[top], memory_order_relaxed);
	LFS_HOOK();
	atomic_store_explicit(&s->head, lfs_pack(0, nxt), memory_order_release);
	return top;
}
