#ifndef SEARCH_HPP
#define SEARCH_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include "span.hpp"

// The index of `key` in a, or std::nullopt if absent. O(n).
std::optional<std::size_t> linear_search(lab::span<const std::int32_t> a, std::int32_t key);

// Same contract, but `a` must be sorted ascending. O(log n).
// If `key` appears several times, any matching index is accepted.
std::optional<std::size_t> binary_search(lab::span<const std::int32_t> a, std::int32_t key);

#endif
