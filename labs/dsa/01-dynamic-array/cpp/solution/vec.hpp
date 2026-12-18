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
		if (cap <= cap_)
			return;
		if (cap > max_size())
			throw std::length_error("Vec::reserve: too many elements");
		auto p = std::make_unique<T[]>(cap); // may throw: nothing has changed yet
		for (std::size_t i = 0; i < len_; i++)
			p[i] = std::move(data_[i]);
		data_ = std::move(p); // the old buffer is freed here
		cap_ = cap;
		reallocs_++;
	}

	// Append x, growing the capacity geometrically (x2, starting at 4).
	void push_back(T x)
	{
		if (len_ == cap_)
			grow();
		data_[len_++] = std::move(x);
	}

	// Remove and return the last element, or std::nullopt if empty.
	std::optional<T> pop_back()
	{
		if (len_ == 0)
			return std::nullopt;
		return std::move(data_[--len_]);
	}

	// Element i, or nullptr if i >= size().
	T *at(std::size_t i) { return i < len_ ? &data_[i] : nullptr; }
	T &operator[](std::size_t i) { return data_[i]; }

	// Insert x before index i (0 <= i <= size()), shifting the tail right.
	// Throws std::out_of_range if i > size().
	void insert(std::size_t i, T x)
	{
		if (i > len_)
			throw std::out_of_range("Vec::insert");
		if (len_ == cap_)
			grow();
		for (std::size_t j = len_; j > i; j--) // from the end, so nothing is overwritten
			data_[j] = std::move(data_[j - 1]);
		data_[i] = std::move(x);
		len_++;
	}

	// Remove element i and return it, shifting the tail left. Throws std::out_of_range if i >= size().
	T remove(std::size_t i)
	{
		if (i >= len_)
			throw std::out_of_range("Vec::remove");
		T x = std::move(data_[i]);
		for (std::size_t j = i; j + 1 < len_; j++)
			data_[j] = std::move(data_[j + 1]);
		len_--;
		return x;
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
