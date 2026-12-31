/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/midi_output.hpp>
#include <mhx/midi_output.h>
#include <mhx-runtime/wait.h>
#include "device.hpp"
#include <errno.h>

// These private runtime calls preserve the outer loop's time and input snapshots.
extern "C" uint32_t mhx_midi_wait_output(uint32_t interests, uint32_t deadline_us, bool timed);
extern "C" uint32_t mhx_midi_cleanup_remaining_us();

namespace mhx
{

WriteResult MidiDispatcher::try_write(const MidiEvent *events, size_t count)
{
	if ((!events && count) || count > m_capacity)
		return WriteResult::Invalid;
	if (m_interrupted && !m_stopping)
		return WriteResult::Stopped;
	const uint32_t outputs = detail::device().midi_output_mask;
	for (size_t i = 0; i < count; ++i)
		if (!events[i].valid() || !(outputs & (1u << events[i].port())))
			return WriteResult::Invalid;
	if (count > space())
		return WriteResult::WouldBlock;

	for (size_t i = 0; i < count; ++i)
	{
		// Recycle freed slots before extending the initialized prefix.
		const uint16_t slot = m_free ? m_free : m_size + 1;
		if (m_free)
			m_free = m_next[slot - 1];
		m_events[slot - 1] = events[i];
		m_next[slot - 1] = 0;
		const unsigned port = events[i].port();
		auto          &lane = m_lanes[port];
		if (lane.m_head)
			m_next[lane.m_tail - 1] = slot;
		else
			lane.m_head = slot;
		lane.m_tail = slot;
		m_active |= 1u << port;
		++m_size;
	}
	return WriteResult::Accepted;
}

void MidiDispatcher::discard()
{
	for (auto &lane : m_lanes)
		lane = {};
	m_active = m_free = m_size = m_cursor = 0;
}

int MidiDispatcher::process()
{
	uint32_t pending = m_active;
	int      sent = 0;
	while (pending && sent < MHX_MIDI_MAX_BATCH)
	{
		const uint32_t ahead = pending & (UINT32_MAX << m_cursor);
		const unsigned port = __builtin_ctz(ahead ? ahead : pending);
		const uint32_t bit = 1u << port;
		auto          &lane = m_lanes[port];
		const uint16_t slot = lane.m_head;
		const auto     event = __builtin_bit_cast(mhx_midi_event_t, m_events[slot - 1]);
		const int      result = mhx_midi_send_event(&event);
		if (result == -EAGAIN)
		{
			// A full USB endpoint blocks every cable. Other destinations can drain.
			pending &= port >= UsbA ? 0xffffu : ~bit;
			continue;
		}
		if (result != 1)
			return -1;
		m_cursor = (port + 1) & 31;
		lane.m_head = m_next[slot - 1];
		if (!lane.m_head)
		{
			m_active &= ~bit;
			pending &= ~bit;
		}
		m_next[slot - 1] = m_free;
		m_free = slot;
		--m_size;
		++sent;
	}
	return sent;
}

uint32_t MidiDispatcher::interests() const
{
	uint32_t mask = m_active >> UsbA ? MHX_USB_WRITABLE : 0;
	for (unsigned port = SerialA; port <= SerialD; ++port)
	{
		const auto head = m_lanes[port].m_head;
		if (head)
			mask |= m_events[head - 1].length() == 1 ? MHX_SERIAL_MIDI_BYTE_WRITABLE(port)
			                                         : MHX_SERIAL_MIDI_WRITABLE(port);
	}
	return mask;
}

bool MidiDispatcher::cleanup_deadline(uint32_t &deadline) const
{
	// Sample live time first, leaving room for returning from main and exit handlers.
	const uint32_t     now = mhx_time_now_us();
	const uint32_t     remaining = mhx_midi_cleanup_remaining_us();
	constexpr uint32_t MARGIN = MHX_MS(5);
	if (remaining <= MARGIN || remaining == UINT32_MAX)
		return false;
	deadline = now + remaining - MARGIN;
	return true;
}

WriteResult MidiDispatcher::wait_for_space(size_t count)
{
	if (count > m_capacity)
		return WriteResult::Invalid;
	if (m_interrupted && !m_stopping)
		return WriteResult::Stopped;
	while (space() < count)
	{
		uint32_t deadline = 0;
		if (m_stopping)
		{
			if (!cleanup_deadline(deadline))
				return WriteResult::Stopped;
		}
		else if (mhx_stop_requested())
		{
			m_interrupted = true;
			return WriteResult::Stopped;
		}
		const int sent = process();
		if (sent < 0)
			return WriteResult::Error;
		if (space() >= count || sent)
			continue;

		// Only sleep when every nonempty lane has refused its next event.
		const uint32_t mask = interests() | (m_stopping ? 0 : MHX_STOP_REQUESTED);
		const uint32_t ready = mhx_midi_wait_output(mask, deadline, m_stopping);
		if (ready & MHX_WAIT_ERROR)
			return WriteResult::Error;
		if (ready & (MHX_STOP_REQUESTED | MHX_DEADLINE_DUE))
		{
			m_interrupted = true;
			return WriteResult::Stopped;
		}
	}
	return WriteResult::Accepted;
}

WriteResult MidiDispatcher::drain_on_stop()
{
	if (!mhx_stop_requested())
		return WriteResult::Invalid;
	m_stopping = true;
	return wait_for_space(m_capacity);
}

WriteResult MidiDispatcher::send(const MidiEvent &event)
{
	auto result = try_send(event);
	if (result != WriteResult::WouldBlock)
		return result;
	result = wait_for_space();
	return result == WriteResult::Accepted ? try_send(event) : result;
}

} // namespace mhx
