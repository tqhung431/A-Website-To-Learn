#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "check.h"
#include "hmap.h"

static struct hmap_slot storage[256];

TEST(put_get_update)
{
	struct hmap m;
	uint32_t v = 0;

	CHECK_EQ(hmap_init(&m, storage, 256, hash_golden), 0);
	CHECK_EQ(hmap_get(&m, 42, &v), -ENOENT);
	CHECK_EQ(hmap_put(&m, 42, 1), 0);
	CHECK_EQ(hmap_put(&m, 7, 2), 0);
	CHECK_EQ(hmap_get(&m, 42, &v), 0);
	CHECK_EQ(v, 1);
	CHECK_EQ(hmap_put(&m, 42, 99), 0); /* update, not a second entry */
	CHECK_EQ(hmap_get(&m, 42, &v), 0);
	CHECK_EQ(v, 99);
	CHECK_EQ(m.used, 2);
	CHECK_EQ(hmap_get(&m, 7, NULL), 0);
}

TEST(any_key_value_is_allowed)
{
	struct hmap m;
	uint32_t v = 1;

	hmap_init(&m, storage, 256, hash_golden);
	CHECK_EQ(hmap_get(&m, 0, &v), -ENOENT); /* empty slots hold key 0: must not match */
	CHECK_EQ(hmap_put(&m, 0, 10), 0);
	CHECK_EQ(hmap_put(&m, UINT32_MAX, 20), 0);
	CHECK_EQ(hmap_get(&m, 0, &v), 0);
	CHECK_EQ(v, 10);
	CHECK_EQ(hmap_get(&m, UINT32_MAX, &v), 0);
	CHECK_EQ(v, 20);
}

/* With hash_identity and cap 16, keys 3, 19, 35 all start at slot 3. */
TEST(collisions_and_tombstones)
{
	struct hmap_slot s[16];
	struct hmap m;
	uint32_t v = 0;

	hmap_init(&m, s, 16, hash_identity);
	CHECK_EQ(hmap_put(&m, 3, 30), 0);
	CHECK_EQ(hmap_put(&m, 19, 190), 0);
	CHECK_EQ(hmap_put(&m, 35, 350), 0);
	CHECK(s[3].key == 3 && s[4].key == 19 && s[5].key == 35);

	CHECK_EQ(hmap_del(&m, 19), 0);
	CHECK_EQ(s[4].state, SLOT_DELETED);
	CHECK_EQ(hmap_get(&m, 19, &v), -ENOENT);
	CHECK_EQ(hmap_get(&m, 35, &v), 0); /* found PAST the tombstone */
	CHECK_EQ(v, 350);
	CHECK_EQ(hmap_del(&m, 19), -ENOENT);
	CHECK_EQ(m.used, 2);
	CHECK_EQ(m.deleted, 1);

	CHECK_EQ(hmap_put(&m, 51, 510), 0); /* new key reuses the tombstone at 4 */
	CHECK(s[4].state == SLOT_USED && s[4].key == 51);
	CHECK_EQ(m.deleted, 0);
	CHECK_EQ(hmap_put(&m, 35, 351), 0); /* update must not create a duplicate */
	CHECK_EQ(m.used, 3);
	CHECK_EQ(hmap_get(&m, 35, &v), 0);
	CHECK_EQ(v, 351);
}

TEST(probe_wraps_around_the_end)
{
	struct hmap_slot s[8];
	struct hmap m;
	uint32_t v = 0;

	hmap_init(&m, s, 8, hash_identity);
	CHECK_EQ(hmap_put(&m, 7, 1), 0);  /* slot 7 */
	CHECK_EQ(hmap_put(&m, 15, 2), 0); /* slot 7 taken: wraps to slot 0 */
	CHECK(s[0].state == SLOT_USED && s[0].key == 15);
	CHECK_EQ(hmap_get(&m, 15, &v), 0);
	CHECK_EQ(v, 2);
}

TEST(load_limit)
{
	struct hmap_slot s[16];
	struct hmap m;

	hmap_init(&m, s, 16, hash_golden);
	CHECK_EQ(m.max_used, 12);
	for (uint32_t k = 0; k < 12; k++)
		CHECK_EQ(hmap_put(&m, k * 1000, k), 0);
	CHECK_EQ(hmap_put(&m, 5, 5), -ENOSPC);
	CHECK_EQ(hmap_put(&m, 0, 77), 0); /* updating an existing key still works */
	CHECK_EQ(hmap_del(&m, 3000), 0);
	CHECK_EQ(hmap_put(&m, 5, 5), 0); /* room again */
}

/* Lookups must terminate even if only tombstones and used slots remain. */
TEST(table_without_empty_slots)
{
	struct hmap_slot s[4];
	struct hmap m;

	hmap_init(&m, s, 4, hash_identity);
	for (uint32_t k = 0; k < 3; k++)
		hmap_put(&m, k, k);
	hmap_del(&m, 0);
	hmap_put(&m, 3, 3); /* goes to slot 3: now no EMPTY slot at all */
	CHECK_EQ(hmap_get(&m, 0, NULL), -ENOENT);
	CHECK_EQ(hmap_get(&m, 4, NULL), -ENOENT);
	CHECK(hmap_probes(&m, 4) <= 4);
}

/* Random operations checked against a plain array "model". */
TEST(matches_reference_model)
{
	enum { KEYS = 300, OPS = 100000 };
	static uint32_t model_val[KEYS];
	static unsigned char model_has[KEYS];
	struct hmap m;
	int mismatches = 0;

	hmap_init(&m, storage, 256, hash_golden);
	srand(7);
	for (int op = 0; op < OPS && mismatches < 5; op++) {
		uint32_t k = (uint32_t)(rand() % KEYS), key = k * 64u, v = (uint32_t)rand(), got = 0;
		int r = rand() % 3;

		if (r == 0) {
			int e = hmap_put(&m, key, v);

			if (e == 0) {
				model_val[k] = v;
				model_has[k] = 1;
			} else if (e != -ENOSPC || model_has[k]) {
				mismatches++;
				CHECK_EQ(e, 0);
			}
		} else if (r == 1) {
			int e = hmap_del(&m, key);

			if (e != (model_has[k] ? 0 : -ENOENT)) {
				mismatches++;
				CHECK_EQ(e, model_has[k] ? 0 : -ENOENT);
			}
			model_has[k] = 0;
		} else {
			int e = hmap_get(&m, key, &got);

			if (e != (model_has[k] ? 0 : -ENOENT) || (e == 0 && got != model_val[k])) {
				mismatches++;
				CHECK_EQ(e, model_has[k] ? 0 : -ENOENT);
			}
		}
	}
	CHECK_EQ(mismatches, 0);
	CHECK(m.used <= m.max_used);
}

TEST(golden_hash_spreads_aligned_keys)
{
	struct hmap m;
	uint32_t total = 0;

	hmap_init(&m, storage, 256, hash_golden);
	for (uint32_t k = 0; k < 128; k++) /* keys 0, 64, 128, ...: like aligned addresses */
		hmap_put(&m, k * 64, k);
	CHECK_EQ(m.used, 128);
	for (uint32_t k = 0; k < 128; k++)
		total += hmap_probes(&m, k * 64);
	CHECK(total < 128 * 2); /* fewer than 2 probes per key on average */
}

int main(void)
{
	RUN(put_get_update);
	RUN(any_key_value_is_allowed);
	RUN(collisions_and_tombstones);
	RUN(probe_wraps_around_the_end);
	RUN(load_limit);
	RUN(table_without_empty_slots);
	RUN(matches_reference_model);
	RUN(golden_hash_spreads_aligned_keys);
	return check_summary();
}
