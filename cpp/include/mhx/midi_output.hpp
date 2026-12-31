/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_OUTPUT_HPP
#define MHX_MIDI_OUTPUT_HPP

#include <mhx/midi_writer.hpp>

namespace mhx
{

/// Shared storage with a FIFO per output. Use MidiOutputQueue<N> to supply the storage.
class MidiDispatcher
{
public:
	MidiDispatcher(const MidiDispatcher &) = delete;
	MidiDispatcher &operator=(const MidiDispatcher &) = delete;

	size_t capacity() const
	{
		return m_capacity;
	}
	size_t size() const
	{
		return m_size;
	}
	size_t space() const
	{
		return m_capacity - m_size;
	}
	bool empty() const
	{
		return m_size == 0;
	}

	/// Try to enqueue a copy without waiting. Retry only on WouldBlock.
	[[nodiscard]] WriteResult try_send(const MidiEvent &event)
	{
		return try_write(&event, 1);
	}
	[[nodiscard]] WriteResult try_write(const MidiEvent &event)
	{
		return try_send(event);
	}

	/// Check every destination before admitting a whole MidiEvent array. No partial writes.
	[[nodiscard]] WriteResult try_write(const MidiEvent *events, size_t count);

	// Prevent an implicit upcast of an array of derived events.
	template <class T> WriteResult try_write(const T *, size_t) = delete;

	/// Enqueue a copy, servicing all pending outputs while waiting for room.
	/// A stop request interrupts a blocked send. No other user handlers run.
	WriteResult send(const MidiEvent &event);

	/// Try a bounded round of output without waiting. Returns the number of events
	/// submitted to the OS, or a negative value on driver failure.
	int process();

	/// Wait for at least count free slots, without reading input or running callbacks.
	[[nodiscard]] WriteResult wait_for_space(size_t count = 1);

	/// Forget pending SDK events. Already submitted OS messages are unaffected.
	void discard();

	/// True if a stop request interrupted a blocking output operation.
	bool interrupted() const
	{
		return m_interrupted;
	}

	/// On graceful stop only, drain within the remaining grace period. This switches
	/// the dispatcher to cleanup mode for the rest of the launch.
	[[nodiscard]] WriteResult drain_on_stop();

protected:
	constexpr MidiDispatcher(MidiEvent *events, uint16_t *next, uint16_t capacity)
		: m_events(events), m_next(next), m_capacity(capacity)
	{
	}

private:
	friend class MidiWait;
	template <class T> friend int run();

	uint32_t interests() const;
	bool cleanup_deadline(uint32_t &deadline) const;
	// Zero represents an empty list. Slots are addressed by index + 1.
	struct Lane
	{
		uint16_t m_head, m_tail;
	};
	Lane       m_lanes[32]{};
	MidiEvent *m_events;
	uint16_t  *m_next;
	uint32_t   m_active = 0;
	uint16_t   m_capacity, m_size = 0, m_free = 0;
	uint8_t    m_cursor = 0;
	bool       m_stopping = false, m_interrupted = false;
};

/// N events shared across all physical destinations. Each slot costs six bytes.
template <size_t N> class MidiOutputQueue final : public MidiDispatcher
{
	static_assert(N > 0 && N <= UINT16_MAX);

public:
	MidiOutputQueue() : MidiDispatcher(m_events, m_links, N)
	{
	}

private:
	MidiEvent m_events[N]{};
	uint16_t  m_links[N]{};
};

} // namespace mhx

#endif // MHX_MIDI_OUTPUT_HPP
