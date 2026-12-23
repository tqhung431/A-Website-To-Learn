// hist.hpp — Lab 0.1 (C++17): count byte values with several threads.
// hist_serial and hist_slice are given. You write hist_parallel in hist.cpp.
#ifndef HIST_HPP
#define HIST_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "span.hpp"

constexpr std::size_t kBins = 256;
constexpr unsigned kMaxThreads = 64;
using Histogram = std::array<std::uint64_t, kBins>;

// h[v] = how many bytes of data equal v. One thread.
Histogram hist_serial(lab::span<const std::uint8_t> data);

// Same result with `threads` threads (1..kMaxThreads), one slice each.
// Throws std::invalid_argument if threads is 0 or above kMaxThreads.
Histogram hist_parallel(lab::span<const std::uint8_t> data, unsigned threads);

// Byte range [first, second) of slice i out of k, for n bytes. Sizes differ by at most one.
std::pair<std::size_t, std::size_t> hist_slice(std::size_t n, unsigned k, unsigned i);

#endif
