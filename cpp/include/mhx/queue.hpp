/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_QUEUE_HPP
#define MHX_QUEUE_HPP

#include <stddef.h>

namespace mhx
{

/// A fixed-capacity FIFO. A full queue rejects new items and keeps all pending items.
/// All N slots are value-initialized and live until the queue is destroyed.
/// Insertion uses copy assignment. Removing an item leaves its slot alive for reuse.
template <class T, size_t N> class Queue
{
	static_assert(N > 0);

public:
	/// Maximum number of pending items.
	static constexpr size_t CAPACITY = N;

	/// Number of pending items.
	constexpr size_t size() const
	{
		return m_size;
	}

	/// Number of free slots.
	constexpr size_t space() const
	{
		return N - m_size;
	}

	/// True when no items are pending.
	constexpr bool empty() const
	{
		return m_size == 0;
	}

	/// True when all slots are occupied.
	constexpr bool full() const
	{
		return m_size == N;
	}

	/// Append a copy. Return false and leave the queue unchanged when full.
	[[nodiscard]] constexpr bool try_push(const T &item)
	{
		if (full())
			return false;
		push_unchecked(item);
		return true;
	}

	/// Access the oldest item, or return nullptr when empty.
	constexpr T *front()
	{
		return empty() ? nullptr : &m_data[m_head];
	}

	/// Read the oldest item, or return nullptr when empty.
	constexpr const T *front() const
	{
		return empty() ? nullptr : &m_data[m_head];
	}

	/// Access the newest item, or return nullptr when empty.
	constexpr T *back()
	{
		return empty() ? nullptr : &(*this)[m_size - 1];
	}

	/// Read the newest item, or return nullptr when empty.
	constexpr const T *back() const
	{
		return empty() ? nullptr : &(*this)[m_size - 1];
	}

	/// Remove the oldest item. Return false when empty.
	constexpr bool pop()
	{
		if (empty())
			return false;
		m_head = (m_head + 1) % N;
		--m_size;
		return true;
	}

	/// Empty the queue in constant time.
	constexpr void clear()
	{
		m_head = m_size = 0;
	}

protected:
	/// Access a slot relative to the oldest item. The index must be below N.
	constexpr T &operator[](size_t index)
	{
		return m_data[(m_head + index) % N];
	}

	/// Read a slot relative to the oldest item. The index must be below N.
	constexpr const T &operator[](size_t index) const
	{
		return m_data[(m_head + index) % N];
	}

	/// Append after the caller has reserved space or removed the oldest item.
	constexpr void push_unchecked(const T &item)
	{
		(*this)[m_size] = item;
		++m_size;
	}

private:
	T      m_data[N]{};
	size_t m_head = 0, m_size = 0;
};

} // namespace mhx

#endif // MHX_QUEUE_HPP
