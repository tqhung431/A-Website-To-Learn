#define _POSIX_C_SOURCE 200809L /* alarm() */

#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "bitmap.h"
#include "check.h"

/* A search that never advances would hang the run: fail it after 20 seconds instead. */
static void on_alarm(int sig)
{
	static const char msg[] = "    FAIL timed out: a search loop never ends (does start always move forward?)\n";

	(void)sig;
	if (write(1, msg, sizeof(msg) - 1) < 0)
		_exit(2);
	_exit(1);
}

static unsigned long rng_state = 88172645463325252UL;

static unsigned long rnd(void)
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 7;
	rng_state ^= rng_state << 17;
	return rng_state;
}

/* Exactly BITS_TO_LONGS(size) words, so ASan reports a read or write one word past the end. */
static unsigned long *map_alloc(size_t size)
{
	unsigned long *m = malloc(BITS_TO_LONGS(size) * sizeof(*m));

	if (!m)
		abort();
	return m;
}

/* Random map with the given density (out of 16); the padding past size is random too. */
static void map_random(unsigned long *m, bool *model, size_t size, unsigned density)
{
	for (size_t w = 0; w < BITS_TO_LONGS(size); w++)
		m[w] = rnd();
	for (size_t i = 0; i < size; i++) {
		model[i] = rnd() % 16 < density;
		if (model[i])
			m[i / BITS_PER_LONG] |= 1UL << (i % BITS_PER_LONG);
		else
			m[i / BITS_PER_LONG] &= ~(1UL << (i % BITS_PER_LONG));
	}
}

static const size_t sizes[] = { 1, 63, 64, 65, 127, 128, 130, 200, 1000 };
#define NSIZES (sizeof(sizes) / sizeof(sizes[0]))

TEST(set_and_clear_ranges)
{
	const size_t size = 300;
	unsigned long *m = map_alloc(size);
	bool model[300];
	int bad = 0;

	memset(m, 0, BITS_TO_LONGS(size) * sizeof(*m));
	memset(model, 0, sizeof(model));
	bitmap_set(m, 60, 10); /* crosses the first word boundary */
	CHECK(m[0] == 0xf000000000000000UL);
	CHECK(m[1] == 0x3fUL);
	bitmap_clear(m, 62, 3);
	CHECK(m[0] == 0x3000000000000000UL);
	CHECK(m[1] == 0x3eUL);
	bitmap_set(m, 0, 0);
	bitmap_clear(m, 0, 0);
	memset(m, 0, BITS_TO_LONGS(size) * sizeof(*m));

	for (int round = 0; round < 5000 && bad < 3; round++) {
		size_t start = rnd() % size, len = rnd() % (size - start + 1);
		bool set = rnd() & 1;

		if (set)
			bitmap_set(m, start, len);
		else
			bitmap_clear(m, start, len);
		for (size_t i = start; i < start + len; i++)
			model[i] = set;
		for (size_t i = 0; i < size; i++)
			if (test_bit(i, m) != model[i]) {
				bad++;
				CHECK_EQ(test_bit(i, m), model[i]);
				break;
			}
	}
	CHECK_EQ(bad, 0);
	bitmap_set(m, 0, size); /* whole map, last word partial: no write past the end */
	CHECK_EQ(find_next_zero_bit(m, size, 0), size);
	free(m);
}

TEST(find_next_matches_model)
{
	int bad = 0;

	for (size_t s = 0; s < NSIZES; s++) {
		size_t size = sizes[s];
		unsigned long *m = map_alloc(size);
		bool *model = malloc(size);

		for (unsigned density = 0; density <= 16; density += 2) {
			map_random(m, model, size, density);
			for (size_t start = 0; start <= size + 1; start++) {
				size_t one = size, zero = size;

				for (size_t i = start; i < size && one == size; i++)
					if (model[i])
						one = i;
				for (size_t i = start; i < size && zero == size; i++)
					if (!model[i])
						zero = i;
				if (find_next_bit(m, size, start) != one ||
				    find_next_zero_bit(m, size, start) != zero) {
					if (bad++ < 3) {
						printf("    size %zu density %u start %zu\n", size, density, start);
						CHECK_EQ(find_next_bit(m, size, start), one);
						CHECK_EQ(find_next_zero_bit(m, size, start), zero);
					}
				}
			}
		}
		free(model);
		free(m);
	}
	CHECK_EQ(bad, 0);
}

static size_t area_model(const bool *model, size_t size, size_t start, size_t nr, size_t align_mask)
{
	for (size_t c = (start + align_mask) & ~align_mask; c < size && nr <= size - c; c += align_mask + 1) {
		size_t k = 0;

		while (k < nr && !model[c + k])
			k++;
		if (k == nr)
			return c;
	}
	return size;
}

TEST(zero_area_matches_model)
{
	static const size_t masks[] = { 0, 1, 3, 7, 15, 63, 127 };
	int bad = 0;

	for (int round = 0; round < 20000 && bad < 3; round++) {
		size_t size = sizes[rnd() % NSIZES], nr = 1 + rnd() % 24;
		size_t mask = masks[rnd() % 7], start = rnd() % (size + 1);
		unsigned long *m = map_alloc(size);
		bool *model = malloc(size);

		map_random(m, model, size, (unsigned)(rnd() % 12));
		size_t want = area_model(model, size, start, nr, mask);
		size_t got = bitmap_find_next_zero_area(m, size, start, nr, mask);

		if (got != want) {
			bad++;
			printf("    size %zu start %zu nr %zu align_mask %zu\n", size, start, nr, mask);
			CHECK_EQ(got, want);
		}
		free(model);
		free(m);
	}
	CHECK_EQ(bad, 0);
}

TEST(pool_matches_model)
{
	enum { N = 1000, LIVE = 64 };
	struct bitmap_pool p = { map_alloc(N), N };
	struct { size_t start, nr; } live[LIVE];
	bool model[N];
	int nlive = 0, bad = 0, allocs = 0, nomem = 0;

	memset(p.map, 0, BITS_TO_LONGS(N) * sizeof(*p.map));
	memset(model, 0, sizeof(model));
	for (int round = 0; round < 20000 && bad < 3; round++) {
		if (nlive < LIVE && (rnd() % 3 || nlive == 0)) {
			size_t nr = 1 + rnd() % (rnd() % 4 ? 16 : 128);
			unsigned order = (unsigned)(rnd() % 6);
			size_t want = area_model(model, N, 0, nr, ((size_t)1 << order) - 1);
			long got = pool_alloc(&p, nr, order);

			if (want == N) {
				nomem++;
				if (got != -ENOMEM && bad++ < 3)
					CHECK_EQ(got, -ENOMEM);
				continue;
			}
			if (got != (long)want) {
				if (bad++ < 3)
					CHECK_EQ(got, (long)want);
				continue;
			}
			allocs++;
			memset(model + want, 1, nr);
			live[nlive].start = want;
			live[nlive++].nr = nr;
		} else {
			int k = (int)(rnd() % (unsigned)nlive);

			if (pool_free(&p, live[k].start, live[k].nr) != 0 && bad++ < 3)
				CHECK(!"pool_free of a live allocation failed");
			memset(model + live[k].start, 0, live[k].nr);
			/* Freeing it again must be refused. */
			if (pool_free(&p, live[k].start, live[k].nr) != -EINVAL && bad++ < 3)
				CHECK(!"double free was not refused");
			live[k] = live[--nlive];
		}
		for (size_t i = 0; i < N; i++)
			if (test_bit(i, p.map) != model[i]) {
				bad++;
				printf("    round %d: bit %zu differs\n", round, i);
				CHECK_EQ(test_bit(i, p.map), model[i]);
				break;
			}
	}
	CHECK_EQ(bad, 0);
	CHECK(allocs > 5000);
	CHECK(nomem > 100);
	free(p.map);
}

TEST(pool_edges)
{
	struct bitmap_pool p = { map_alloc(100), 100 };

	memset(p.map, 0, BITS_TO_LONGS(100) * sizeof(*p.map));
	CHECK_EQ(pool_alloc(&p, 0, 0), -EINVAL);
	CHECK_EQ(pool_alloc(&p, 1, (unsigned)BITS_PER_LONG), -EINVAL);
	CHECK_EQ(pool_alloc(&p, 101, 0), -ENOMEM);
	CHECK_EQ(pool_alloc(&p, 1, 7), 0);        /* align 128: only index 0 fits */
	CHECK_EQ(pool_alloc(&p, 1, 7), -ENOMEM);
	CHECK_EQ(pool_alloc(&p, 3, 2), 4);
	CHECK_EQ(pool_alloc(&p, 92, 0), 7);       /* fills 7..98 */
	CHECK_EQ(pool_alloc(&p, 4, 0), -ENOMEM);  /* free: 1-3 and 99, no run of 4 */
	CHECK_EQ(pool_alloc(&p, 1, 0), 1);
	CHECK_EQ(pool_free(&p, 4, 3), 0);
	CHECK_EQ(pool_free(&p, 4, 3), -EINVAL);   /* double free */
	CHECK_EQ(pool_free(&p, 2, 1), -EINVAL);   /* never allocated */
	CHECK_EQ(pool_free(&p, 98, 2), -EINVAL);  /* 99 is free: nothing must change */
	CHECK(test_bit(98, p.map));
	CHECK_EQ(pool_free(&p, 99, 2), -EINVAL);  /* runs past the pool */
	CHECK_EQ(pool_free(&p, 0, 0), -EINVAL);
	CHECK_EQ(pool_free(&p, 7, (size_t)-1), -EINVAL); /* start + nr overflows */
	CHECK_EQ(pool_alloc(&p, 5, 0), 2);        /* 2..6 */
	free(p.map);
}

int main(void)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	signal(SIGALRM, on_alarm);
	alarm(20);
	RUN(set_and_clear_ranges);
	RUN(find_next_matches_model);
	RUN(zero_area_matches_model);
	RUN(pool_matches_model);
	RUN(pool_edges);
	return check_summary();
}
