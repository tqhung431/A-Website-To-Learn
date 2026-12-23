// hist.cpp — Lab 0.1. This first version is WRONG on purpose: every thread adds into the
// same Histogram, and `h[v]++` is a read, an add and a write that another thread can slip
// in between. Run `make race` to see counts go missing and `make` to see ThreadSanitizer
// name the race. Then fix hist_parallel (see the TODO).
#include "hist.hpp"

#include <stdexcept>
#include <thread>
#include <vector>

Histogram hist_serial(lab::span<const std::uint8_t> data)
{
	Histogram h{};
	for (std::uint8_t b : data)
		h[b]++;
	return h;
}

std::pair<std::size_t, std::size_t> hist_slice(std::size_t n, unsigned k, unsigned i)
{
	std::size_t base = n / k, extra = n % k;
	std::size_t first = i * base + (i < extra ? i : extra);
	return { first, first + base + (i < extra ? 1 : 0) };
}

Histogram hist_parallel(lab::span<const std::uint8_t> data, unsigned threads)
{
	if (threads == 0 || threads > kMaxThreads)
		throw std::invalid_argument("hist_parallel: threads must be 1..64");

	Histogram h{}; // shared by every thread: this is the bug
	std::vector<std::thread> pool;
	for (unsigned i = 0; i < threads; i++) {
		auto [first, last] = hist_slice(data.size(), threads, i);
		pool.emplace_back([&h, data, first = first, last = last] {
			for (std::size_t j = first; j < last; j++)
				h[data[j]]++; // data race: read-modify-write on shared memory
		});
	}
	for (auto &t : pool)
		t.join();

	// TODO: remove the race without a lock. Make a std::vector<Histogram> locals(threads),
	// let thread i count into locals[i] only, and after joining ALL threads add the locals
	// up. join() is the synchronisation: everything a thread wrote is visible afterwards.
	return h;
}
