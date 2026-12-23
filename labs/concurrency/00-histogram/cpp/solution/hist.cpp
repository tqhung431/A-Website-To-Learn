// hist.cpp — Lab 0.1, reference solution: every thread counts into its own Histogram; the
// calling thread adds them up after join(). No shared writes, so no lock is needed.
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

	std::vector<Histogram> locals(threads); // value-initialised: all zero
	std::vector<std::thread> pool;
	for (unsigned i = 0; i < threads; i++) {
		auto [first, last] = hist_slice(data.size(), threads, i);
		pool.emplace_back([&local = locals[i], data, first = first, last = last] {
			for (std::size_t j = first; j < last; j++)
				local[data[j]]++; // only this thread touches locals[i]
		});
	}

	Histogram h{};
	for (unsigned i = 0; i < threads; i++) {
		pool[i].join(); // after this, locals[i] is safe to read
		for (std::size_t v = 0; v < kBins; v++)
			h[v] += locals[i][v];
	}
	return h;
}
