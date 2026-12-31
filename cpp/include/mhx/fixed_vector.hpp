/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_FIXED_VECTOR_HPP
#define MHX_FIXED_VECTOR_HPP

#include <stddef.h>

namespace mhx
{

/// Contiguous storage for up to N values, with no dynamic allocation.
/// All slots are initialized with the vector and live until its destruction.
/// Insertion and ordered removal use copy assignment. Removing an item or
/// clearing the vector leaves unused slots alive for reuse.
template <class T, size_t N> class FixedVector
{
	static_assert(N > 0);

public:
	/// Maximum number of elements.
	static constexpr size_t CAPACITY = N;

	/// Number of elements currently in use.
	constexpr size_t size() const
	{
		return m_size;
	}

	/// Number of elements that can still be appended.
	constexpr size_t space() const
	{
		return N - m_size;
	}

	/// True when the vector contains no elements.
	constexpr bool empty() const
	{
		return m_size == 0;
	}

	/// True when no more elements fit.
	constexpr bool full() const
	{
		return m_size == N;
	}

	/// Access the contiguous array of `size()` elements.
	constexpr T *data()
	{
		return m_data;
	}

	/// Read the contiguous array of `size()` elements.
	constexpr const T *data() const
	{
		return m_data;
	}

	/// Start of the active range.
	constexpr T *begin()
	{
		return m_data;
	}

	/// Start of the read-only active range.
	constexpr const T *begin() const
	{
		return m_data;
	}

	/// One past the last element.
	constexpr T *end()
	{
		return m_data + m_size;
	}

	/// One past the last read-only element.
	constexpr const T *end() const
	{
		return m_data + m_size;
	}

	/// Access an element. The index must be less than `size()`.
	constexpr T &operator[](size_t index)
	{
		return m_data[index];
	}

	/// Read an element. The index must be less than `size()`.
	constexpr const T &operator[](size_t index) const
	{
		return m_data[index];
	}

	/// Access the first element, or return nullptr when empty.
	constexpr T *front()
	{
		return empty() ? nullptr : m_data;
	}

	/// Read the first element, or return nullptr when empty.
	constexpr const T *front() const
	{
		return empty() ? nullptr : m_data;
	}

	/// Access the last element, or return nullptr when empty.
	constexpr T *back()
	{
		return empty() ? nullptr : &m_data[m_size - 1];
	}

	/// Read the last element, or return nullptr when empty.
	constexpr const T *back() const
	{
		return empty() ? nullptr : &m_data[m_size - 1];
	}

	/// Append a copy. Return false and leave the vector unchanged when full.
	[[nodiscard]] constexpr bool try_push_back(const T &value)
	{
		if (full())
			return false;
		m_data[m_size] = value;
		++m_size;
		return true;
	}

	/// Remove the last element. Return false when empty.
	constexpr bool pop_back()
	{
		if (empty())
			return false;
		--m_size;
		return true;
	}

	/// Remove an element and shift later elements left, preserving their order.
	/// Return false if the index is outside the active range.
	constexpr bool erase(size_t index)
	{
		if (index >= m_size)
			return false;
		for (size_t i = index + 1; i < m_size; ++i)
			m_data[i - 1] = m_data[i];
		--m_size;
		return true;
	}

	/// Empty the vector in constant time.
	constexpr void clear()
	{
		m_size = 0;
	}

private:
	T      m_data[N]{};
	size_t m_size = 0;
};

} // namespace mhx

#endif // MHX_FIXED_VECTOR_HPP
