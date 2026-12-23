// lab::span<T>: a view of n contiguous T (a pointer and a length), for the C++17 labs.
//
// It is the subset of C++20's std::span the labs use, with the same names, so code written
// against it reads like std::span code: on a C++20 compiler, `std::span` is a drop-in
// replacement. The labs target C++17 because many embedded and older toolchains stop there.
//
//   lab::span<const int32_t> s = vec;     // from a std::vector, std::array or C array
//   lab::span<int32_t> t{ptr, n};         // from a pointer and a count
//   auto u = lab::span(vec);              // the element type is deduced
//   s.size()  s[i]  s.first(k)  s.last(k)  s.subspan(off, k)  for (auto x : s)
//
// Like std::span, it does not own the elements and does not check bounds: an index past
// the end is undefined behaviour, which is what ASan and UBSan are there to catch.
#ifndef LAB_SPAN_HPP
#define LAB_SPAN_HPP

#include <array>
#include <cstddef>
#include <iterator>
#include <type_traits>
#include <vector>

namespace lab {

inline constexpr std::size_t dynamic_extent = static_cast<std::size_t>(-1);

template <typename T>
class span {
public:
	using element_type = T;
	using value_type = std::remove_cv_t<T>;
	using size_type = std::size_t;
	using pointer = T *;
	using reference = T &;
	using iterator = T *;

	constexpr span() noexcept = default;
	constexpr span(T *data, std::size_t size) noexcept : data_(data), size_(size) {}
	constexpr span(T *first, T *last) noexcept : data_(first), size_(static_cast<std::size_t>(last - first)) {}

	template <std::size_t N>
	constexpr span(T (&a)[N]) noexcept : data_(a), size_(N) {}

	// std::array and std::vector of T, or of non-const T when T is const.
	template <typename U, std::size_t N, typename = std::enable_if_t<std::is_convertible_v<U (*)[], T (*)[]>>>
	constexpr span(std::array<U, N> &a) noexcept : data_(a.data()), size_(N) {}
	template <typename U, std::size_t N, typename = std::enable_if_t<std::is_convertible_v<const U (*)[], T (*)[]>>>
	constexpr span(const std::array<U, N> &a) noexcept : data_(a.data()), size_(N) {}
	template <typename U, typename A, typename = std::enable_if_t<std::is_convertible_v<U (*)[], T (*)[]>>>
	span(std::vector<U, A> &v) noexcept : data_(v.data()), size_(v.size()) {}
	template <typename U, typename A, typename = std::enable_if_t<std::is_convertible_v<const U (*)[], T (*)[]>>>
	span(const std::vector<U, A> &v) noexcept : data_(v.data()), size_(v.size()) {}

	// span<T> -> span<const T>.
	template <typename U, typename = std::enable_if_t<std::is_convertible_v<U (*)[], T (*)[]>>>
	constexpr span(const span<U> &s) noexcept : data_(s.data()), size_(s.size()) {}

	constexpr T *data() const noexcept { return data_; }
	constexpr std::size_t size() const noexcept { return size_; }
	constexpr std::size_t size_bytes() const noexcept { return size_ * sizeof(T); }
	[[nodiscard]] constexpr bool empty() const noexcept { return size_ == 0; }

	constexpr T &operator[](std::size_t i) const noexcept { return data_[i]; }
	constexpr T &front() const noexcept { return data_[0]; }
	constexpr T &back() const noexcept { return data_[size_ - 1]; }
	constexpr T *begin() const noexcept { return data_; }
	constexpr T *end() const noexcept { return data_ + size_; }
	constexpr std::reverse_iterator<T *> rbegin() const noexcept { return std::reverse_iterator<T *>(end()); }
	constexpr std::reverse_iterator<T *> rend() const noexcept { return std::reverse_iterator<T *>(begin()); }

	constexpr span first(std::size_t n) const noexcept { return { data_, n }; }
	constexpr span last(std::size_t n) const noexcept { return { data_ + (size_ - n), n }; }
	constexpr span subspan(std::size_t off, std::size_t n = dynamic_extent) const noexcept
	{
		return { data_ + off, n == dynamic_extent ? size_ - off : n };
	}

private:
	T *data_ = nullptr;
	std::size_t size_ = 0;
};

// Deduction guides: lab::span(x) picks the element type, as std::span(x) does.
template <typename T, std::size_t N>
span(T (&)[N]) -> span<T>;
template <typename T, std::size_t N>
span(std::array<T, N> &) -> span<T>;
template <typename T, std::size_t N>
span(const std::array<T, N> &) -> span<const T>;
template <typename T, typename A>
span(std::vector<T, A> &) -> span<T>;
template <typename T, typename A>
span(const std::vector<T, A> &) -> span<const T>;
template <typename T>
span(T *, std::size_t) -> span<T>;

} // namespace lab

#endif
