/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_RING_BUFFER_HPP
#define MHX_RING_BUFFER_HPP

#include <mhx/queue.hpp>

namespace mhx
{

/// Keep the latest N samples. Index 0 is the oldest sample and size() - 1 the newest.
/// Only indices below size() are readable. Use Queue instead if no item may be lost.
/// Slots are value-initialized once and reused by copy assignment.
template <class T, size_t N> class RingBuffer : private Queue<T, N>
{
	using Base = Queue<T, N>;

public:
	using Base::back;
	using Base::CAPACITY;
	using Base::empty;
	using Base::front;
	using Base::full;
	using Base::size;
	using Base::space;
	using Base::operator[];
	using Base::clear;

	/// Append a sample, overwriting the oldest one if the buffer is full.
	constexpr void push(const T &sample)
	{
		if (full())
			Base::pop();
		Base::push_unchecked(sample);
	}
};

} // namespace mhx

#endif // MHX_RING_BUFFER_HPP
