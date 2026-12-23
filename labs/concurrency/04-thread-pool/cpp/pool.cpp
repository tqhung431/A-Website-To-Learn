// pool.cpp — Lab 4.1. The starter workers exit at once and enqueue refuses every job.
#include "pool.hpp"

ThreadPool::~ThreadPool()
{
	// TODO: under the lock, stopping_ = true; then has_work_.notify_all(); then join every
	// thread. Workers keep taking jobs until the queue is empty, so queued jobs still run.
	for (auto &t : threads_)
		t.join();
}

void ThreadPool::enqueue(std::function<void()> job)
{
	// TODO: under the lock: if stopping_, throw std::runtime_error; push_back the job,
	// ++pending_, has_work_.notify_one().
	(void)job;
	throw std::logic_error("TODO: ThreadPool::enqueue");
}

void ThreadPool::worker()
{
	// TODO: loop: wait on has_work_ until the queue is not empty or stopping_; if the
	// queue is empty (so stopping_), return. Move the front job out, pop it, UNLOCK, run
	// it, lock again, --pending_, and notify_all on all_done_ when it reaches 0.
	// A job never throws: packaged_task stores exceptions in the future.
	(void)pending_;  // (only so that the starter compiles with clang's -Wunused-private-field;
	(void)stopping_; //  delete these two lines when you write the function)
}

void ThreadPool::wait()
{
	// TODO: wait on all_done_ until pending_ == 0.
}
