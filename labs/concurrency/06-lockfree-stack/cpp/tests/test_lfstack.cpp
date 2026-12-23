// Tests for Lab 6.1 (C++), under ThreadSanitizer. Only the main thread calls CHECK.
#include <atomic>
#include <thread>
#include <vector>

#include <pthread.h>

#include "check.h"
#include "lfstack.hpp"
#include "watchdog.h"

using S = LockFreeStack;

TEST(lifo_in_one_thread)
{
	S s(4);
	CHECK_EQ(s.pop(), S::kEmpty);
	s.push(2);
	s.push(0);
	s.push(3);
	CHECK_EQ(s.pop(), 3u);
	CHECK_EQ(s.pop(), 0u);
	s.push(1);
	CHECK_EQ(s.pop(), 1u);
	CHECK_EQ(s.pop(), 2u);
	CHECK_EQ(s.pop(), S::kEmpty);
}

TEST(every_change_bumps_the_tag)
{
	S s(2);
	auto t0 = S::tag_of(s.head());
	s.push(0);
	s.pop();
	CHECK(S::tag_of(s.head()) != t0);
}

// ABA replayed: see the C test for the story.
static pthread_barrier_t aba_paused, aba_resume;
static std::atomic<int> aba_calls{ 0 };
static thread_local bool is_thread_a = false;

static void aba_hook()
{
	if (!is_thread_a)
		return;
	if (aba_calls++ == 0) {
		pthread_barrier_wait(&aba_paused);
		pthread_barrier_wait(&aba_resume);
	}
}

TEST(aba_does_not_corrupt_the_stack)
{
	S s(3);
	s.push(2);
	s.push(1);
	s.push(0);
	pthread_barrier_init(&aba_paused, nullptr, 2);
	pthread_barrier_init(&aba_resume, nullptr, 2);
	aba_calls = 0;
	S::pop_hook = aba_hook;
	std::uint32_t a_got = 99;
	std::thread a([&] {
		is_thread_a = true;
		a_got = s.pop();
	});
	pthread_barrier_wait(&aba_paused);
	std::uint32_t m0 = s.pop(), m1 = s.pop();
	s.push(m0);
	pthread_barrier_wait(&aba_resume);
	a.join();
	S::pop_hook = nullptr;
	CHECK_EQ(m0, 0u);
	CHECK_EQ(m1, 1u);
	CHECK_EQ(a_got, 0u);
	CHECK(aba_calls >= 2);
	CHECK_EQ(s.pop(), 2u);
	CHECK_EQ(s.pop(), S::kEmpty);
	pthread_barrier_destroy(&aba_paused);
	pthread_barrier_destroy(&aba_resume);
}

TEST(stress_no_node_lost_or_duplicated)
{
	constexpr std::uint32_t kNodes = 64;
	S s(kNodes);
	std::vector<std::atomic<int>> owner(kNodes);
	for (std::uint32_t i = 0; i < kNodes; i++)
		s.push(i);
	std::atomic<long> doubles{ 0 }, pops{ 0 };
	std::vector<std::thread> t;
	for (int k = 0; k < 4; k++)
		t.emplace_back([&] {
			for (int i = 0; i < 50000; i++) {
				std::uint32_t idx = s.pop();
				if (idx == S::kEmpty)
					continue;
				if (idx >= kNodes || owner[idx].exchange(1) != 0) {
					doubles++;
					continue;
				}
				pops++;
				owner[idx] = 0;
				s.push(idx);
			}
		});
	for (auto &th : t)
		th.join();
	CHECK_EQ(doubles.load(), 0);
	CHECK(pops.load() > 100000);
	std::vector<int> seen(kNodes, 0);
	std::uint32_t count = 0;
	int bad = 0;
	for (std::uint32_t idx; (idx = s.pop()) != S::kEmpty && count <= kNodes; count++)
		bad += idx >= kNodes || seen[idx]++;
	CHECK_EQ(count, kNodes);
	CHECK_EQ(bad, 0);
}

int main()
{
	watchdog(60);
	RUN(lifo_in_one_thread);
	RUN(every_change_bumps_the_tag);
	RUN(aba_does_not_corrupt_the_stack);
	RUN(stress_no_node_lost_or_duplicated);
	return check_summary();
}
