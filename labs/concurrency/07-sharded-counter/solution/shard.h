/*
 * shard.h — Lab 7.1, reference solution: one cache line per shard.
 */
#ifndef SHARD_H
#define SHARD_H

#include <stdatomic.h>
#include <stdint.h>

#define CACHE_LINE 64

struct shard {
	_Alignas(CACHE_LINE) _Atomic uint64_t value;
};

#endif /* SHARD_H */
