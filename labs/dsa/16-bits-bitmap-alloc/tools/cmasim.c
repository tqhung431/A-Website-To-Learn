/*
 * cmasim — fragmentation of a CMA-like region.
 *
 *   cmasim [MiB] [rounds]
 *
 * One bit per 4 KiB page. Small and medium buffers come and go while the region is
 * about 95% full; then random buffers are freed until half the region is free, and
 * a driver asks for ever larger contiguous buffers.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bitmap.h"

#define MAX_LIVE 100000

static unsigned long rng_state = 2463534242UL;

static unsigned long rnd(void)
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 7;
	rng_state ^= rng_state << 17;
	return rng_state;
}

static unsigned order_of(size_t nr)
{
	unsigned o = 0;

	while (((size_t)1 << o) < nr)
		o++;
	return o > 8 ? 8 : o; /* like CONFIG_CMA_ALIGNMENT=8: at most 1 MiB alignment */
}

static size_t largest_free_run(const struct bitmap_pool *p)
{
	size_t best = 0, i = find_next_zero_bit(p->map, p->nbits, 0);

	while (i < p->nbits) {
		size_t end = find_next_bit(p->map, p->nbits, i);

		if (end - i > best)
			best = end - i;
		i = find_next_zero_bit(p->map, p->nbits, end);
	}
	return best;
}

int main(int argc, char **argv)
{
	size_t mib = argc > 1 ? strtoul(argv[1], NULL, 0) : 256;
	long rounds = argc > 2 ? strtol(argv[2], NULL, 0) : 200000;
	static const size_t sizes[] = { 1, 1, 1, 1, 2, 4, 4, 16, 16, 64, 256 };
	static struct { size_t start, nr; } live[MAX_LIVE];
	struct bitmap_pool p;
	size_t used = 0, nlive = 0, failed = 0;

	if (mib == 0 || mib > 4096) {
		fprintf(stderr, "MiB must be 1..4096\n");
		return 2;
	}
	p.nbits = mib * 256;
	p.map = calloc(BITS_TO_LONGS(p.nbits), sizeof(*p.map));
	if (!p.map)
		return 1;

	for (long r = 0; r < rounds; r++) {
		if (used < p.nbits * 95 / 100 && nlive < MAX_LIVE) {
			size_t nr = sizes[rnd() % (sizeof(sizes) / sizeof(sizes[0]))];
			long s = pool_alloc(&p, nr, order_of(nr));

			if (s < 0) {
				failed++;
				continue;
			}
			live[nlive].start = (size_t)s;
			live[nlive++].nr = nr;
			used += nr;
		} else {
			size_t k = rnd() % nlive;

			if (pool_free(&p, live[k].start, live[k].nr) != 0) {
				fprintf(stderr, "pool_free failed\n");
				return 1;
			}
			used -= live[k].nr;
			live[k] = live[--nlive];
		}
	}

	while (used > p.nbits / 2) {
		size_t k = rnd() % nlive;

		pool_free(&p, live[k].start, live[k].nr);
		used -= live[k].nr;
		live[k] = live[--nlive];
	}

	printf("region %zu MiB = %zu pages, %ld rounds, %zu buffers live, %zu small allocations failed\n",
	       mib, p.nbits, rounds, nlive, failed);
	printf("free: %zu pages (%zu MiB), largest free run %zu pages (%zu KiB)\n",
	       p.nbits - used, (p.nbits - used) / 256, largest_free_run(&p), largest_free_run(&p) * 4);

	/* One character per 1/64 of the region: . empty  - <25%  + <75%  # <100%  @ full */
	size_t cell = p.nbits / 64 ? p.nbits / 64 : 1;

	printf("map: ");
	for (size_t c = 0; c + cell <= p.nbits; c += cell) {
		size_t n = 0;

		for (size_t i = c; i < c + cell; i++)
			n += test_bit(i, p.map);
		putchar(n == 0 ? '.' : n * 4 < cell ? '-' : n * 4 < cell * 3 ? '+' : n < cell ? '#' : '@');
	}
	putchar('\n');

	for (size_t want = 256; want <= p.nbits; want *= 2) {
		long s = pool_alloc(&p, want, order_of(want));

		printf("  contiguous %5zu KiB (%4zu pages): %s\n", want * 4, want,
		       s >= 0 ? "ok" : "-ENOMEM");
		if (s < 0)
			break;
		pool_free(&p, (size_t)s, want);
	}
	free(p.map);
	return 0;
}
