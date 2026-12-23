/*
 * shard.h — Lab 7.1. YOU EDIT THIS FILE TOO: give struct shard its own cache line.
 *
 * Right now four shards fit in 32 bytes, so all of them share ONE 64-byte cache line: when
 * thread 0 adds to shard 0, the line leaves the other cores, and their next add to shard 1,
 * 2 or 3 must fetch it back. That is false sharing: no shared data, all the cost.
 *
 * TODO: make every struct shard start on its own 64-byte line, for example by declaring
 * the field as  _Alignas(CACHE_LINE) _Atomic uint64_t value;
 * (sizeof then rounds up to 64 as well). The tests check both.
 */
#ifndef SHARD_H
#define SHARD_H

#include <stdatomic.h>
#include <stdint.h>

#define CACHE_LINE 64

struct shard {
	_Atomic uint64_t value;
};

#endif /* SHARD_H */
