// Tests for Lab 5.1 (C++), under ThreadSanitizer. The spinlock protects a PLAIN counter, so
// a missing acquire/release shows up as a data race. Only the main thread calls CHECK.
#include <atomic>
#include <chrono>
#include <mutex>
#include <pthread.h>
#include <thread>
#include <vector>

#include "check.h"
#include "spinseq.hpp"
#include "watchdog.h"

using namespace std::chrono_literals;

TEST(trylock_in_one_thread)
{
	SpinLock s;
	CHECK(s.try_lock());
	CHECK(!s.try_lock());
	s.unlock();
	CHECK(s.try_lock());
	s.unlock();
	{
		std::lock_guard<SpinLock> g(s);
		CHECK(!s.try_lock());
	}
	CHECK(s.try_lock());
	s.unlock();
}

TEST(spinlock_protects_a_plain_counter)
{
	SpinLock s;
	long counter = 0; // plain: protected by s
	std::vector<std::thread> t;
	for (int i = 0; i < 4; i++)
		t.emplace_back([&] {
			for (int k = 0; k < 50000; k++) {
				std::lock_guard<SpinLock> g(s);
				counter++;
			}
		});
	for (auto &th : t)
		th.join();
	CHECK_EQ(counter, 200000);
}

TEST(lock_waits_while_held)
{
	SpinLock s;
	std::atomic<bool> done{ false };
	s.lock();
	std::thread t([&] { std::lock_guard<SpinLock> g(s); done = true; });
	std::this_thread::sleep_for(100ms);
	CHECK(!done);
	s.unlock();
	t.join();
	CHECK(done);
}

TEST(seqlock_in_one_thread)
{
	SeqPair p;
	p.write(3, -3);
	CHECK_EQ(p.seq(), 2u);
	unsigned retries = 99;
	auto [x, y] = p.read(&retries);
	CHECK_EQ(x, 3);
	CHECK_EQ(y, -3);
	CHECK_EQ(retries, 0u);
	p.write(4, -4);
	CHECK_EQ(p.seq(), 4u);
}

TEST(seqlock_readers_never_see_a_torn_pair)
{
	SeqPair p;
	std::atomic<bool> writer_done{ false };
	std::atomic<int> reading{ 0 }; // readers that have done their first read
	pthread_barrier_t start; // 3 readers + the writer start together
	pthread_barrier_init(&start, nullptr, 4);
	struct Seen {
		long reads = 0, torn = 0, backwards = 0;
	};
	std::vector<Seen> seen(3);
	std::vector<std::thread> readers;
	for (int i = 0; i < 3; i++)
		readers.emplace_back([&, i] {
			long last = 0;
			pthread_barrier_wait(&start);
			while (!writer_done) {
				auto [x, y] = p.read();
				if (seen[i].reads++ == 0)
					reading++;
				seen[i].torn += x + y != 0;
				seen[i].backwards += x < last;
				last = x;
			}
		});
	std::thread writer([&] {
		pthread_barrier_wait(&start);
		while (reading < 3) // a slow machine may not have run them yet
			std::this_thread::yield();
		for (long i = 1; i <= 200000; i++)
			p.write(i, -i);
		writer_done = true;
	});
	writer.join();
	for (auto &r : readers)
		r.join();
	pthread_barrier_destroy(&start);
	long reads = 0, torn = 0, backwards = 0;
	for (const auto &s : seen) {
		reads += s.reads;
		torn += s.torn;
		backwards += s.backwards;
	}
	CHECK(reads > 0);
	CHECK_EQ(torn, 0);
	CHECK_EQ(backwards, 0);
	CHECK_EQ(p.seq(), 400000u);
	CHECK_EQ(p.read().first, 200000);
}

int main()
{
	watchdog(60);
	RUN(trylock_in_one_thread);
	RUN(spinlock_protects_a_plain_counter);
	RUN(lock_waits_while_held);
	RUN(seqlock_in_one_thread);
	RUN(seqlock_readers_never_see_a_torn_pair);
	return check_summary();
}
