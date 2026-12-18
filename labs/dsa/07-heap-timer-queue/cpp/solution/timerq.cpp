#include "timerq.hpp"

void TimerQueue::place(std::size_t i, Timer &t)
{
	heap_[i] = &t;
	t.idx = i;
}

// Move the timer at i up while it is earlier than its parent.
void TimerQueue::sift_up(std::size_t i)
{
	Timer &t = *heap_[i];

	while (i > 0) {
		std::size_t parent = (i - 1) / 2;

		if (!timer_less(t, *heap_[parent]))
			break;
		place(i, *heap_[parent]); // parent moves down: a "hole" moves up
		i = parent;
	}
	place(i, t);
}

// Move the timer at i down while a child is earlier than it.
void TimerQueue::sift_down(std::size_t i)
{
	Timer &t = *heap_[i];

	for (;;) {
		std::size_t c = 2 * i + 1; // left child

		if (c >= n_)
			break;
		if (c + 1 < n_ && timer_less(*heap_[c + 1], *heap_[c]))
			c++; // the earlier of the two children
		if (!timer_less(*heap_[c], t))
			break;
		place(i, *heap_[c]);
		i = c;
	}
	place(i, t);
}

AddResult TimerQueue::add(Timer &t, std::uint32_t expires)
{
	if (t.idx != Timer::not_queued)
		return AddResult::already_queued;
	if (n_ == heap_.size())
		return AddResult::full;
	t.expires = expires;
	t.seq = next_seq_++;
	place(n_++, t);
	sift_up(n_ - 1);
	return AddResult::ok;
}

bool TimerQueue::cancel(Timer &t)
{
	if (t.idx >= n_ || heap_[t.idx] != &t)
		return false;
	std::size_t i = t.idx;
	Timer &last = *heap_[--n_];

	t.idx = Timer::not_queued;
	if (&last != &t) {
		// The last timer fills the hole. It may belong above or below it.
		place(i, last);
		if (i > 0 && timer_less(last, *heap_[(i - 1) / 2]))
			sift_up(i);
		else
			sift_down(i);
	}
	return true;
}

Timer *TimerQueue::pop_expired(std::uint32_t now)
{
	Timer *t = peek();

	if (!t || tick_before(now, t->expires))
		return nullptr;
	cancel(*t);
	return t;
}
