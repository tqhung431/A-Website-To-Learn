/*
 * lfstack.h — Lab 6.1: a lock-free stack (Treiber stack) of node indices.
 *
 * The nodes are the indices 0..n-1 of a pool the caller owns (a free list of buffers, of
 * connection slots, of DMA descriptors). push and pop never lock: each reads the head,
 * prepares the new head, and installs it with one compare-and-swap (CAS); if another
 * thread changed the head in between, the CAS fails and the loop tries again.
 *
 * The head is 64 bits: a 32-bit TAG that grows on every change, and the top index. The tag
 * is what defeats the ABA problem: a head that went A -> B -> A has the same index but a
 * different tag, so a stale CAS fails. You write lfs_push and lfs_pop in lfstack.c.
 */
#ifndef LFSTACK_H
#define LFSTACK_H

#include <stdatomic.h>
#include <stdint.h>

#define LFS_EMPTY UINT32_MAX /* "no node": an empty stack, or the end of the list */

struct lfstack {
	_Atomic uint64_t head;   /* (tag << 32) | (top index + 1); low half 0 = empty */
	_Atomic uint32_t *next;  /* next[i]: the node under node i, or LFS_EMPTY */
	uint32_t n;
};

/* Given. The head word: build it, and take it apart. */
static inline uint64_t lfs_pack(uint32_t tag, uint32_t index)
{
	return ((uint64_t)tag << 32) | (uint32_t)(index + 1); /* LFS_EMPTY + 1 == 0 */
}
static inline uint32_t lfs_index(uint64_t head) { return (uint32_t)head - 1; }
static inline uint32_t lfs_tag(uint64_t head) { return (uint32_t)(head >> 32); }

/* Given: an empty stack for nodes 0..n-1 (n < LFS_EMPTY). 0, or -1 if out of memory. */
int lfs_init(struct lfstack *s, uint32_t n);
void lfs_destroy(struct lfstack *s);

/* Push node idx, which the caller owns (it is not on the stack). */
void lfs_push(struct lfstack *s, uint32_t idx);

/* Pop the top node: the caller now owns it. LFS_EMPTY if the stack is empty. */
uint32_t lfs_pop(struct lfstack *s);

/*
 * Test hook. lfs_pop must call LFS_HOOK() once per attempt, AFTER reading the next index
 * and BEFORE its CAS. The tests use it to pause a thread at exactly that point and replay
 * an ABA interleaving. It does nothing unless a test sets lfs_pop_hook.
 */
extern void (*lfs_pop_hook)(void);
#define LFS_HOOK()                   \
	do {                         \
		if (lfs_pop_hook)    \
			lfs_pop_hook(); \
	} while (0)

#endif /* LFSTACK_H */
