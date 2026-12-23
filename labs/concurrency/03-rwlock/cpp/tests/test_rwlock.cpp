// Tests for Lab 3.1 (C++), under ThreadSanitizer. Only the main thread calls CHECK.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <shared_mutex>
#include <thread>
#include <vector>

#include <pthread.h>

#include "check.h"
#include "rwlock.hpp"
#include "watchdog.h"

using namespace std::chrono_literals;

TEST(one_thread_lock_and_unlock)
{
	RwLock rw;
	rw.lock_shared();
	CHECK_EQ(rw.readers(), 1);
	rw.unlock_shared();
	CHECK_EQ(rw.readers(), 0);
	{
		std::lock_guard<RwLock> g(rw); // works with the standard guards
		CHECK(rw.writer());
	}
	CHECK(!rw.writer());
	CHECK_EQ(rw.waiting_writers(), 0);
}

// Four readers meet at a barrier while holding the lock: only possible if they share it.
TEST(readers_share_the_lock)
{
	RwLock rw;
	pthread_barrier_t inside;
	pthread_barrier_init(&inside, nullptr, 4);
	std::vector<std::thread> t;
	for (int i = 0; i < 4; i++)
		t.emplace_back([&] {
			std::shared_lock<RwLock> g(rw);
			pthread_barrier_wait(&inside);
		});
	for (auto &th : t)
		th.join();
	CHECK_EQ(rw.readers(), 0);
	pthread_barrier_destroy(&inside);
}

TEST(writer_waits_for_readers_and_readers_for_writer)
{
	RwLock rw;
	rw.lock_shared();
	std::atomic<bool> wdone{ false };
	std::thread w([&] { std::lock_guard<RwLock> g(rw); wdone = true; });
	std::this_thread::sleep_for(100ms);
	CHECK(!wdone);
	rw.unlock_shared();
	w.join();
	CHECK(wdone);

	rw.lock();
	std::atomic<bool> rdone{ false };
	std::thread r([&] { std::shared_lock<RwLock> g(rw); rdone = true; });
	std::this_thread::sleep_for(100ms);
	CHECK(!rdone);
	rw.unlock();
	r.join();
	CHECK(rdone);
}

TEST(waiting_writer_blocks_new_readers)
{
	RwLock rw;
	std::atomic<int> order{ 0 };
	int wticket = -1, rticket = -1;
	std::atomic<bool> wdone{ false }, rdone{ false };
	rw.lock_shared();
	std::thread w([&] { std::lock_guard<RwLock> g(rw); wticket = order++; wdone = true; });
	std::this_thread::sleep_for(100ms);
	std::thread r([&] { std::shared_lock<RwLock> g(rw); rticket = order++; rdone = true; });
	std::this_thread::sleep_for(100ms);
	CHECK(!rdone); // the new reader waits behind the waiting writer
	CHECK(!wdone);
	rw.unlock_shared();
	w.join();
	r.join();
	CHECK_EQ(wticket, 0);
	CHECK_EQ(rticket, 1);
}

TEST(writer_unlock_wakes_every_waiting_reader)
{
	RwLock rw;
	pthread_barrier_t inside;
	pthread_barrier_init(&inside, nullptr, 3);
	rw.lock();
	std::vector<std::thread> t;
	for (int i = 0; i < 3; i++)
		t.emplace_back([&] {
			std::shared_lock<RwLock> g(rw);
			pthread_barrier_wait(&inside);
		});
	std::this_thread::sleep_for(100ms);
	rw.unlock();
	for (auto &th : t)
		th.join();
	CHECK_EQ(rw.readers(), 0);
	pthread_barrier_destroy(&inside);
}

TEST(config_readers_never_see_half_an_update)
{
	RwLock rw;
	std::uint64_t version = 0, checksum = 7; // protected by rw; checksum == version * 31 + 7
	std::vector<long> bad(6, 0);
	std::vector<std::thread> t;
	for (int i = 0; i < 6; i++)
		t.emplace_back([&, i] {
			for (int k = 0; k < 20000; k++) {
				std::shared_lock<RwLock> g(rw);
				if (checksum != version * 31 + 7)
					bad[i]++;
			}
		});
	for (int i = 0; i < 2; i++)
		t.emplace_back([&] {
			for (int k = 0; k < 2000; k++) {
				std::lock_guard<RwLock> g(rw);
				version++;
				checksum = version * 31 + 7;
			}
		});
	for (auto &th : t)
		th.join();
	long total = 0;
	for (long b : bad)
		total += b;
	CHECK_EQ(total, 0);
	CHECK_EQ(version, 4000);
	CHECK_EQ(checksum, 4000 * 31 + 7);
}

int main()
{
	watchdog(60);
	RUN(one_thread_lock_and_unlock);
	RUN(readers_share_the_lock);
	RUN(writer_waits_for_readers_and_readers_for_writer);
	RUN(waiting_writer_blocks_new_readers);
	RUN(writer_unlock_wakes_every_waiting_reader);
	RUN(config_readers_never_see_half_an_update);
	return check_summary();
}
