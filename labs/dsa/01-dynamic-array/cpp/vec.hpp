#ifndef VEC_HPP
#define VEC_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

// A growable array that owns its buffer (RAII): the destructor frees it, a move hands it over,
// and copying is not allowed. reallocs() counts buffer (re)allocations, for the tests.
template <typename T>
class Vec {
public:
	Vec() = default;
	Vec(const Vec &) = delete;
	Vec &operator=(const Vec &) = delete;
	Vec(Vec &&other) noexcept
		: data_(std::move(other.data_)), len_(std::exchange(other.len_, 0)),
		  cap_(std::exchange(other.cap_, 0)), reallocs_(std::exchange(other.reallocs_, 0))
	{
	}
	Vec &operator=(Vec &&other) noexcept
	{
		data_ = std::move(other.data_);
		len_ = std::exchange(other.len_, 0);
		cap_ = std::exchange(other.cap_, 0);
		reallocs_ = std::exchange(other.reallocs_, 0);
		return *this;
	}

	std::size_t size() const { return len_; }
	std::size_t capacity() const { return cap_; }
	std::size_t reallocs() const { return reallocs_; }
	T *data() { return data_.get(); }

	// The largest capacity whose size in bytes fits in a size_t.
	static constexpr std::size_t max_size() { return std::numeric_limits<std::size_t>::max() / sizeof(T); }

	// Room for at least `cap` elements. Throws std::length_error if cap > max_size() (the size
	// in bytes would wrap around), std::bad_alloc if memory runs out. On a throw, *this is unchanged.
	void reserve(std::size_t cap)
	{
		// TODO (Lab 1.1):
		//  1. If cap <= cap_ there is nothing to do.
		//  2. Throw std::length_error if cap > max_size() (cap * sizeof(T) would wrap around).
		//  3. Allocate the new buffer FIRST (std::make_unique<T[]>(cap)): if it throws, *this is untouched.
		//  4. Move the len_ elements over, take the new buffer, update cap_ and reallocs_.
		(void)cap;
	}

	// Append x, growing the capacity geometrically (x2, starting at 4).
	void push_back(T x)
	{
		// TODO (Lab 1.1): grow() when full, then append.
		(void)x;
	}

	// Remove and return the last element, or std::nullopt if empty.
	std::optional<T> pop_back()
	{
		// TODO (Lab 1.1)
		return std::nullopt;
	}

	// Element i, or nullptr if i >= size().
	T *at(std::size_t i) { return i < len_ ? &data_[i] : nullptr; }
	T &operator[](std::size_t i) { return data_[i]; }

	// Insert x before index i (0 <= i <= size()), shifting the tail right.
	// Throws std::out_of_range if i > size().
	void insert(std::size_t i, T x)
	{
		// TODO (Lab 1.1): check i, grow() if full, shift [i, len_) right by one FROM THE END, store x.
		(void)i;
		(void)x;
	}

	// Remove element i and return it, shifting the tail left. Throws std::out_of_range if i >= size().
	T remove(std::size_t i)
	{
		// TODO (Lab 1.1): check i, take the element, shift the tail left, shrink len_.
		(void)i;
		return T{};
	}

private:
	void grow()
	{
		if (cap_ > max_size() / 2) // doubling would pass max_size()
			throw std::length_error("Vec: cannot grow");
		reserve(cap_ ? 2 * cap_ : 4);
	}

	std::unique_ptr<T[]> data_;
	std::size_t len_ = 0;      // number of elements in use
	std::size_t cap_ = 0;      // number of elements allocated
	std::size_t reallocs_ = 0; // how many times the buffer was (re)allocated
};

#endif
