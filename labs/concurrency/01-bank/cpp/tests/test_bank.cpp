// Tests for Lab 1.1 (C++). ThreadSanitizer fails a data race and an inconsistent lock
// order; the watchdog fails a real deadlock. Only the main thread calls CHECK.
#include <cstdint>
#include <thread>
#include <vector>

#include "bank.hpp"
#include "check.h"
#include "watchdog.h"

constexpr std::size_t kAccounts = 8;
constexpr std::int64_t kStart = 1000;

static std::uint64_t xorshift(std::uint64_t &s)
{
	s ^= s << 13;
	s ^= s >> 7;
	s ^= s << 17;
	return s;
}

TEST(rules_in_one_thread)
{
	Bank b(4, 100);
	CHECK(b.transfer(1, 1, 10) == Transfer::Invalid);
	CHECK(b.transfer(0, 4, 10) == Transfer::Invalid);
	CHECK(b.transfer(9, 0, 10) == Transfer::Invalid);
	CHECK(b.transfer(0, 1, 0) == Transfer::Invalid);
	CHECK(b.transfer(0, 1, -5) == Transfer::Invalid);
	CHECK(b.transfer(0, 1, 101) == Transfer::InsufficientFunds);
	CHECK_EQ(b.balance(0), 100);
	CHECK(b.transfer(0, 1, 30) == Transfer::Ok);
	CHECK(b.transfer(3, 2, 100) == Transfer::Ok);
	CHECK_EQ(b.balance(0), 70);
	CHECK_EQ(b.balance(1), 130);
	CHECK_EQ(b.balance(2), 200);
	CHECK_EQ(b.balance(3), 0);
	CHECK_EQ(b.total(), 400);
}

// Random transfers; returns how many went through.
static long random_transfers(Bank &b, std::uint64_t seed, int ops)
{
	long done = 0;
	for (int i = 0; i < ops; i++) {
		std::size_t from = xorshift(seed) % b.size(), to = xorshift(seed) % b.size();
		auto amount = static_cast<std::int64_t>(1 + xorshift(seed) % 50);
		if (b.transfer(from, to, amount) == Transfer::Ok)
			done++;
	}
	return done;
}

TEST(concurrent_transfers_keep_the_money)
{
	Bank b(kAccounts, kStart);
	std::vector<long> done(8);
	std::vector<std::thread> t;
	for (int i = 0; i < 8; i++)
		t.emplace_back([&b, &d = done[i], i] { d = random_transfers(b, 1000 + i, 40000); });
	for (auto &th : t)
		th.join();
	long sum = 0;
	for (long d : done)
		sum += d;
	CHECK(sum > 100000);
	CHECK_EQ(b.total(), kAccounts * kStart);
	for (std::size_t i = 0; i < kAccounts; i++)
		CHECK(b.balance(i) >= 0);
}

// 0 -> 1 and 1 -> 0 at the same time: "lock from, then to" deadlocks here.
TEST(opposite_directions_do_not_deadlock)
{
	Bank b(2, kStart);
	std::thread t1([&b] { for (int i = 0; i < 100000; i++) b.transfer(0, 1, 1); });
	std::thread t2([&b] { for (int i = 0; i < 100000; i++) b.transfer(1, 0, 1); });
	t1.join();
	t2.join();
	CHECK_EQ(b.total(), 2 * kStart);
}

// While money moves, every total must still be exact.
TEST(audit_during_transfers_sees_exact_total)
{
	Bank b(kAccounts, kStart);
	std::vector<std::thread> t;
	for (int i = 0; i < 4; i++)
		t.emplace_back([&b, i] { random_transfers(b, 77 + i, 30000); });
	int bad = 0;
	std::thread auditor([&b, &bad] {
		for (int i = 0; i < 3000; i++)
			if (b.total() != static_cast<std::int64_t>(kAccounts) * kStart)
				bad++;
	});
	for (auto &th : t)
		th.join();
	auditor.join();
	CHECK_EQ(bad, 0);
	CHECK_EQ(b.total(), kAccounts * kStart);
}

int main()
{
	watchdog(60);
	RUN(rules_in_one_thread);
	RUN(concurrent_transfers_keep_the_money);
	RUN(opposite_directions_do_not_deadlock);
	RUN(audit_during_transfers_sees_exact_total);
	return check_summary();
}
