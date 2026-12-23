/*
 * spinseq.h — Lab 5.1: two synchronisation tools built straight on C11 atomics.
 *
 * A spinlock: a mutex that never sleeps. lock() keeps retrying an atomic exchange until it
 * wins. Right for very short critical sections on a machine with spare cores (and in
 * kernels and interrupt handlers, which cannot sleep); wrong for anything long.
 *
 * A seqlock: for data that is read very often and written rarely, like a clock or a
 * position. Readers take no lock at all: they read a sequence number, read the data, read
 * the sequence number again, and retry if a write happened in between. One writer at a
 * time (callers serialise writers, for example with the spinlock).
 */
#ifndef SPINSEQ_H
#define SPINSEQ_H

#include <stdatomic.h>
#include <stdbool.h>

/* Tell the CPU "I am spinning": saves power, and on x86 frees the core's other thread. */
static inline void spin_pause(void)
{
#if defined(__x86_64__) || defined(__i386__)
	__builtin_ia32_pause();
#elif defined(__aarch64__)
	__asm__ volatile("yield");
#endif
}

struct spinlock {
	atomic_bool locked;
};

void spin_init(struct spinlock *s);   /* given */
bool spin_trylock(struct spinlock *s); /* true if this call took the lock */
void spin_lock(struct spinlock *s);
void spin_unlock(struct spinlock *s);

/* A seqlock protecting a pair of numbers. The data fields are atomics too: a reader may
 * read them WHILE the writer writes them, and that must not be a data race. */
struct seqpair {
	atomic_uint seq; /* even: stable; odd: a write is in progress */
	atomic_long x, y;
};

void seq_init(struct seqpair *p);                 /* given: x = y = 0, seq = 0 */
void seq_write(struct seqpair *p, long x, long y); /* one writer at a time */
/* Read a consistent (x, y). Returns how many times it had to retry. */
unsigned seq_read(struct seqpair *p, long *x, long *y);

#endif /* SPINSEQ_H */
