#include <csignal>
#include <cstdio>
#include <stdexcept>
#include <unistd.h>
#include <vector>

#include "bitmap.hpp"
#include "check.h"

// A search that never advances would hang the run: fail it after 20 seconds instead.
static void on_alarm(int)
{
	static const char msg[] = "    FAIL timed out: a search loop never ends (does start always move forward?)\n";

	if (write(1, msg, sizeof(msg) - 1) < 0)
		_exit(2);
	_exit(1);
}

static std::uint64_t rng_state = 88172645463325252u;

static std::uint64_t rnd()
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 7;
	rng_state ^= rng_state << 17;
	return rng_state;
}

// Exactly words_for(size) words, so ASan reports a read or write one word past the end.
using Map = std::vector<Word>;

// Random map with the given density (out of 16); the padding past size is random too.
static void map_random(Map &m, std::vector<bool> &model, std::size_t size, unsigned density)
{
	for (Word &w : m)
		w = rnd();
	for (std::size_t i = 0; i < size; i++) {
		model[i] = rnd() % 16 < density;
		if (model[i])
			m[i / bits_per_word] |= Word{ 1 } << (i % bits_per_word);
		else
			m[i / bits_per_word] &= ~(Word{ 1 } << (i % bits_per_word));
	}
}

static const std::size_t sizes[] = { 1, 63, 64, 65, 127, 128, 130, 200, 1000 };

TEST(set_and_clear_ranges)
{
	const std::size_t size = 300;
	Map m(words_for(size), 0);
	std::vector<bool> model(size);
	int bad = 0;

	bitmap_set(m, 60, 10); // crosses the first word boundary
	CHECK(m[0] == 0xf000000000000000u);
	CHECK(m[1] == 0x3fu);
	bitmap_clear(m, 62, 3);
	CHECK(m[0] == 0x3000000000000000u);
	CHECK(m[1] == 0x3eu);
	bitmap_set(m, 0, 0);
	bitmap_clear(m, 0, 0);
	m.assign(m.size(), 0);

	for (int round = 0; round < 5000 && bad < 3; round++) {
		std::size_t start = rnd() % size, len = rnd() % (size - start + 1);
		bool set = rnd() & 1;

		if (set)
			bitmap_set(m, start, len);
		else
			bitmap_clear(m, start, len);
		for (std::size_t i = start; i < start + len; i++)
			model[i] = set;
		for (std::size_t i = 0; i < size; i++)
			if (test_bit(i, m) != model[i]) {
				bad++;
				CHECK_EQ(test_bit(i, m), model[i]);
				break;
			}
	}
	CHECK_EQ(bad, 0);
	bitmap_set(m, 0, size); // whole map, last word partial: no write past the end
	CHECK_EQ(find_next_zero_bit(m, size, 0), size);
}

TEST(find_next_matches_model)
{
	int bad = 0;

	for (std::size_t size : sizes) {
		Map m(words_for(size));
		std::vector<bool> model(size);

		for (unsigned density = 0; density <= 16; density += 2) {
			map_random(m, model, size, density);
			for (std::size_t start = 0; start <= size + 1; start++) {
				std::size_t one = size, zero = size;

				for (std::size_t i = start; i < size && one == size; i++)
					if (model[i])
						one = i;
				for (std::size_t i = start; i < size && zero == size; i++)
					if (!model[i])
						zero = i;
				if (find_next_bit(m, size, start) != one || find_next_zero_bit(m, size, start) != zero) {
					if (bad++ < 3) {
						std::printf("    size %zu density %u start %zu\n", size, density, start);
						CHECK_EQ(find_next_bit(m, size, start), one);
						CHECK_EQ(find_next_zero_bit(m, size, start), zero);
					}
				}
			}
		}
	}
	CHECK_EQ(bad, 0);
}

static std::size_t area_model(const std::vector<bool> &model, std::size_t size, std::size_t start,
			      std::size_t nr, std::size_t align_mask)
{
	for (std::size_t c = (start + align_mask) & ~align_mask; c < size && nr <= size - c; c += align_mask + 1) {
		std::size_t k = 0;

		while (k < nr && !model[c + k])
			k++;
		if (k == nr)
			return c;
	}
	return size;
}

TEST(zero_area_matches_model)
{
	static const std::size_t masks[] = { 0, 1, 3, 7, 15, 63, 127 };
	int bad = 0;

	for (int round = 0; round < 20000 && bad < 3; round++) {
		std::size_t size = sizes[rnd() % std::size(sizes)], nr = 1 + rnd() % 24;
		std::size_t mask = masks[rnd() % 7], start = rnd() % (size + 1);
		Map m(words_for(size));
		std::vector<bool> model(size);

		map_random(m, model, size, (unsigned)(rnd() % 12));
		std::size_t want = area_model(model, size, start, nr, mask);
		std::size_t got = find_next_zero_area(m, size, start, nr, mask);

		if (got != want) {
			bad++;
			std::printf("    size %zu start %zu nr %zu align_mask %zu\n", size, start, nr, mask);
			CHECK_EQ(got, want);
		}
	}
	CHECK_EQ(bad, 0);
}

TEST(pool_matches_model)
{
	constexpr std::size_t N = 1000, LIVE = 64;
	struct Live {
		std::size_t start, nr;
	};
	BitmapPool p(N);
	std::vector<Live> live;
	std::vector<bool> model(N);
	int bad = 0, allocs = 0, nomem = 0;

	for (int round = 0; round < 20000 && bad < 3; round++) {
		if (live.size() < LIVE && (rnd() % 3 || live.empty())) {
			std::size_t nr = 1 + rnd() % (rnd() % 4 ? 16 : 128);
			unsigned order = (unsigned)(rnd() % 6);
			std::size_t want = area_model(model, N, 0, nr, (std::size_t{ 1 } << order) - 1);
			std::optional<std::size_t> got = p.alloc(nr, order);

			if (want == N) {
				nomem++;
				if (got && bad++ < 3)
					CHECK_EQ(*got, -1); // should be nullopt
				continue;
			}
			if (got != want) {
				if (bad++ < 3)
					CHECK_EQ(got.value_or(N), want);
				continue;
			}
			allocs++;
			for (std::size_t i = 0; i < nr; i++)
				model[want + i] = true;
			live.push_back({ want, nr });
		} else {
			std::size_t k = rnd() % live.size();

			if (!p.free(live[k].start, live[k].nr) && bad++ < 3)
				CHECK(!"free of a live allocation failed");
			for (std::size_t i = 0; i < live[k].nr; i++)
				model[live[k].start + i] = false;
			// Freeing it again must be refused.
			if (p.free(live[k].start, live[k].nr) && bad++ < 3)
				CHECK(!"double free was not refused");
			live[k] = live.back();
			live.pop_back();
		}
		for (std::size_t i = 0; i < N; i++)
			if (test_bit(i, p.map()) != model[i]) {
				bad++;
				std::printf("    round %d: bit %zu differs\n", round, i);
				CHECK_EQ(test_bit(i, p.map()), model[i]);
				break;
			}
	}
	CHECK_EQ(bad, 0);
	CHECK(allocs > 5000);
	CHECK(nomem > 100);
}

TEST(pool_edges)
{
	BitmapPool p(100);

	CHECK_THROWS(p.alloc(0, 0), std::invalid_argument);
	CHECK_THROWS(p.alloc(1, (unsigned)bits_per_word), std::invalid_argument);
	CHECK(!p.alloc(101, 0));
	CHECK(p.alloc(1, 7) == 0u); // align 128: only index 0 fits
	CHECK(!p.alloc(1, 7));
	CHECK(p.alloc(3, 2) == 4u);
	CHECK(p.alloc(92, 0) == 7u); // fills 7..98
	CHECK(!p.alloc(4, 0));       // free: 1-3 and 99, no run of 4
	CHECK(p.alloc(1, 0) == 1u);
	CHECK(p.free(4, 3));
	CHECK(!p.free(4, 3));  // double free
	CHECK(!p.free(2, 1));  // never allocated
	CHECK(!p.free(98, 2)); // 99 is free: nothing must change
	CHECK(test_bit(98, p.map()));
	CHECK(!p.free(99, 2)); // runs past the pool
	CHECK(!p.free(0, 0));
	CHECK(!p.free(7, (std::size_t)-1)); // start + nr overflows
	CHECK(p.alloc(5, 0) == 2u);         // 2..6
}

int main()
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	std::signal(SIGALRM, on_alarm);
	alarm(20);
	RUN(set_and_clear_ranges);
	RUN(find_next_matches_model);
	RUN(zero_area_matches_model);
	RUN(pool_matches_model);
	RUN(pool_edges);
	return check_summary();
}
