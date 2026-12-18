#include "timerq.hpp"

// TODO (Lab 4.1). The heap lives in heap_[0 .. n_-1]:
//     parent(i) = (i - 1) / 2,   children(i) = 2i + 1 and 2i + 2
// Order with timer_less(). Every store into heap_ goes through place(), which also sets idx.
//
//  - add:    already_queued if t.idx != Timer::not_queued, full if n_ == heap_.size().
//            Set expires and seq (next_seq_++), put t at the end, sift it UP.
//  - cancel: false unless t.idx < n_ and heap_[t.idx] == &t. Move the LAST timer into t's
//            slot, shrink n_, then sift that timer up OR down (it can go either way).
//            Set t.idx = Timer::not_queued.
//  - pop_expired: if the earliest timer has expires <= now (use tick_before, not <), remove
//            it as in cancel and return it; otherwise return nullptr.

void TimerQueue::place(std::size_t i, Timer &t)
{
	(void)i;
	(void)t;
}

void TimerQueue::sift_up(std::size_t i)
{
	(void)i;
}

void TimerQueue::sift_down(std::size_t i)
{
	(void)i;
}

AddResult TimerQueue::add(Timer &t, std::uint32_t expires)
{
	(void)t;
	(void)expires;
	return AddResult::full;
}

bool TimerQueue::cancel(Timer &t)
{
	(void)t;
	return false;
}

Timer *TimerQueue::pop_expired(std::uint32_t now)
{
	(void)now;
	return nullptr;
}
