/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_QUEUE_HPP
#define MHX_MIDI_QUEUE_HPP

#include <mhx/midi_writer.hpp>
#include <mhx/queue.hpp>

namespace mhx
{

/// Fixed FIFO for intermediate MIDI events, including app-defined virtual destinations.
template <size_t N> class MidiQueue : private Queue<MidiEvent, N>
{
	using Base = Queue<MidiEvent, N>;

public:
	using Base::CAPACITY;
	using Base::empty;
	using Base::full;
	using Base::pop;
	using Base::size;
	using Base::space;

	/// Enqueue one valid event, or leave it to the caller.
	[[nodiscard]] WriteResult try_write(const MidiEvent &event)
	{
		return try_write(&event, 1);
	}

	/// Validate every event before copying the entire batch. Never overwrite pending events.
	[[nodiscard]] WriteResult try_write(const MidiEvent *events, size_t count)
	{
		if ((!events && count) || count > N)
			return WriteResult::Invalid;
		for (size_t i = 0; i < count; ++i)
			if (!events[i].valid())
				return WriteResult::Invalid;
		if (count > space())
			return WriteResult::WouldBlock;
		for (size_t i = 0; i < count; ++i)
			Base::push_unchecked(events[i]);
		return WriteResult::Accepted;
	}

	// Prevent an implicit upcast of an array of derived events.
	template <class T> WriteResult try_write(const T *, size_t) = delete;

	/// Inspect the next event without removing it, or return nullptr when empty.
	constexpr const MidiEvent *front() const
	{
		return Base::front();
	}

	/// Forget all pending events.
	constexpr void discard()
	{
		Base::clear();
	}
};

} // namespace mhx

#endif // MHX_MIDI_QUEUE_HPP
