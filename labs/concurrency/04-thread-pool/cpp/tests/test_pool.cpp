// Tests for Lab 4.1 (C++), under ThreadSanitizer. Only the main thread calls CHECK.
#include <atomic>
#include <chrono>
#include <future>
#include <stdexcept>
#include <thread>
#include <vector>

#include <pthread.h>

#include "check.h"
#include "pool.hpp"
#include "watchdog.h"

using namespace std::chrono_literals;

TEST(rejects_bad_sizes)
{
	CHECK_THROWS(ThreadPool(0), std::invalid_argument);
	CHECK_THROWS(ThreadPool(65), std::invalid_argument);
}

TEST(futures_carry_results_and_exceptions)
{
	ThreadPool pool(4);
	std::vector<std::future<long>> f;
	for (long i = 0; i < 1000; i++)
		f.push_back(pool.submit([i] { return i * i; }));
	long bad = 0;
	for (long i = 0; i < 1000; i++)
		bad += f[i].get() != i * i;
	CHECK_EQ(bad, 0);
	auto boom = pool.submit([]() -> int { throw std::out_of_range("boom"); });
	CHECK_THROWS(boom.get(), std::out_of_range);
}

TEST(runs_every_task_and_wait_orders_results)
{
	ThreadPool pool(4);
	std::atomic<long> counter{ 0 };
	std::vector<long> squares(2000); // plain writes, read after wait()
	for (int i = 0; i < 10000; i++)
		pool.submit([&] { counter++; });
	for (long i = 0; i < 2000; i++)
		pool.submit([&squares, i] { squares[i] = i * i; });
	pool.wait();
	CHECK_EQ(counter.load(), 10000);
	long bad = 0;
	for (long i = 0; i < 2000; i++)
		bad += squares[i] != i * i;
	CHECK_EQ(bad, 0);
	for (int i = 0; i < 500; i++)
		pool.submit([&] { counter++; });
	pool.wait();
	CHECK_EQ(counter.load(), 10500);
}

TEST(tasks_run_in_parallel)
{
	ThreadPool pool(4);
	pthread_barrier_t meet;
	pthread_barrier_init(&meet, nullptr, 4);
	std::atomic<int> met{ 0 };
	for (int i = 0; i < 4; i++)
		pool.submit([&] { pthread_barrier_wait(&meet); met++; });
	pool.wait();
	CHECK_EQ(met.load(), 4);
	pthread_barrier_destroy(&meet);
}

TEST(wait_includes_running_tasks)
{
	ThreadPool pool(2);
	std::vector<int> done(4, 0);
	for (int i = 0; i < 4; i++)
		pool.submit([&done, i] { std::this_thread::sleep_for(50ms); done[i] = 1; });
	pool.wait();
	CHECK_EQ(done[0] + done[1] + done[2] + done[3], 4);
}

static void tree(ThreadPool &pool, std::atomic<long> &n, int depth)
{
	n++;
	if (depth > 0) {
		pool.submit([&pool, &n, depth] { tree(pool, n, depth - 1); });
		pool.submit([&pool, &n, depth] { tree(pool, n, depth - 1); });
	}
}

TEST(tasks_can_submit_tasks)
{
	ThreadPool pool(4);
	std::atomic<long> n{ 0 };
	pool.submit([&] { tree(pool, n, 10); });
	pool.wait();
	CHECK_EQ(n.load(), 2047);
}

TEST(destructor_runs_the_queued_tasks)
{
	std::atomic<long> n{ 0 };
	{
		ThreadPool pool(2);
		for (int i = 0; i < 2; i++) // keep both workers busy, so the rest is still queued
			pool.submit([&] { std::this_thread::sleep_for(std::chrono::milliseconds(50)); n++; });
		for (int i = 2; i < 1000; i++)
			pool.submit([&] { n++; });
	} // no wait(): the destructor itself must drain the queue
	CHECK_EQ(n.load(), 1000);
}

int main()
{
	watchdog(60);
	RUN(rejects_bad_sizes);
	RUN(futures_carry_results_and_exceptions);
	RUN(runs_every_task_and_wait_orders_results);
	RUN(tasks_run_in_parallel);
	RUN(wait_includes_running_tasks);
	RUN(tasks_can_submit_tasks);
	RUN(destructor_runs_the_queued_tasks);
	return check_summary();
}
