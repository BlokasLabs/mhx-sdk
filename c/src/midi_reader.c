/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/midi_reader.h>
#include <mhx-runtime/serial_midi.h>
#include <mhx-runtime/usb_midi.h>
#include <errno.h>

/// Decode prefetched bytes before refilling the serial reader. A nonblocking call processes at
/// most one batch.
///
/// @param wait Keep refilling until an event, requested gap or error occurs.
/// @param[out] gap_ports Optional source mask. A gap ends the call even if the tagged byte does
/// not complete an event.
/// @return `1` for an event, `0` if none completed or a negative error.
static int read_serial_midi_event(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	bool                            wait,
	uint32_t                       *gap_ports,
	mhx_midi_timing_t              *timing
)
{
	if (!reader || !event)
		return -1;
	if (reader->data_only && timing)
		return -ENOTSUP;
	uint32_t *stamps = reader->data_only ? NULL : reader->timestamps_us;
	if (gap_ports)
		*gap_ports = 0;
	do
	{
		if (!mhx_serial_midi_reader_pending(reader))
		{
			size_t capacity = sizeof(reader->items) / sizeof(reader->items[0]);
			int    n = wait ? mhx_serial_midi_read_wait(reader->items, capacity, stamps)
			                : mhx_serial_midi_read(reader->items, capacity, stamps);
			if (n <= 0)
				return n;
			reader->count = (uint8_t)n;
			reader->next = 0;
		}
		while (mhx_serial_midi_reader_pending(reader))
		{
			unsigned                       index = reader->next++;
			const mhx_serial_midi_input_t *item = &reader->items[index];
			int                            result = mhx_serial_midi_decode(
				&reader->decoder,
				item,
				event,
				stamps ? &stamps[index] : NULL,
				timing
			);
			if (result >= 0 && gap_ports && (item->flags & MHX_SERIAL_MIDI_GAP_BEFORE))
			{
				*gap_ports = 1u << item->source;
				return result;
			}
			if (result)
				return result;
		}
	} while (wait);
	return 0;
}

int mhx_serial_midi_read_event_wait(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	mhx_midi_timing_t              *timing
)
{
	return read_serial_midi_event(reader, event, true, NULL, timing);
}

int mhx_serial_midi_read_event(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	mhx_midi_timing_t              *timing
)
{
	return read_serial_midi_event(reader, event, false, NULL, timing);
}

int mhx_serial_midi_read_event_ex(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	uint32_t                       *gap_ports,
	mhx_midi_timing_t              *timing
)
{
	return gap_ports ? read_serial_midi_event(reader, event, false, gap_ports, timing) : -1;
}

int mhx_serial_midi_read_event_wait_ex(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	uint32_t                       *gap_ports,
	mhx_midi_timing_t              *timing
)
{
	return gap_ports ? read_serial_midi_event(reader, event, true, gap_ports, timing) : -1;
}

/// Drain decoded events before advancing to the next USB packet. When refilling, reset only the
/// cables in the gap mask before decoding the new batch.
///
/// @return `1` for an event, `0` if none completed or a negative error. A zero result can still
/// report a gap.
static int read_usb_event(
	mhx_usb_midi_event_reader_t *reader,
	mhx_midi_event_t            *event,
	uint32_t                    *gap_ports,
	mhx_midi_timing_t           *timing
)
{
	if (!reader || !event)
		return -1;
	if (reader->data_only && timing)
		return -ENOTSUP;
	uint32_t *stamps = reader->data_only ? NULL : reader->timestamps_us;
	if (gap_ports)
		*gap_ports = 0;
	if (!mhx_usb_midi_reader_pending(reader))
	{
		uint32_t gaps;
		int      n = mhx_usb_midi_read_meta(
			reader->packets,
			MHX_MIDI_MAX_BATCH,
			&reader->generation,
			&gaps,
			stamps
		);
		if (n < 0)
			return n;
		if (gaps)
		{
			/* The packet decoder only knows a generation. Apply the more
			   precise cable mask even when the caller ignores the gap. */
			for (unsigned i = 0; i < MHX_USB_MIDI_MAX_PORTS; ++i)
				if (gaps & (1u << (MHX_USB_MIDI_PORT_A + i)))
					reader->decoder.cables[i] = (mhx_midi_stream_decoder_t){0};
			reader->decoder.generation = reader->generation;
			if (gap_ports)
				*gap_ports = gaps;
		}
		if (!n)
			return 0;
		reader->packet_next = 0;
		reader->packet_count = (uint8_t)n;
	}
	while (reader->event_next == reader->event_count)
	{
		if (reader->packet_next == reader->packet_count)
			return 0;
		unsigned index = reader->packet_next++;
		int      n = mhx_usb_midi_decode(
			&reader->decoder,
			reader->generation,
			&reader->packets[index],
			reader->events,
			stamps ? &stamps[index] : NULL,
			stamps ? reader->timings : NULL
		);
		if (n < 0)
			return n;
		reader->event_next = 0;
		reader->event_count = (uint8_t)n;
		if (!n && gap_ports && *gap_ports)
			return 0;
	}
	if (timing)
		*timing = reader->timings[reader->event_next];
	*event = reader->events[reader->event_next++];
	return 1;
}

int mhx_usb_midi_read_event(
	mhx_usb_midi_event_reader_t *reader,
	mhx_midi_event_t            *event,
	mhx_midi_timing_t           *timing
)
{
	return read_usb_event(reader, event, NULL, timing);
}

int mhx_usb_midi_read_event_ex(
	mhx_usb_midi_event_reader_t *reader,
	mhx_midi_event_t            *event,
	uint32_t                    *gap_ports,
	mhx_midi_timing_t           *timing
)
{
	return gap_ports ? read_usb_event(reader, event, gap_ports, timing) : -1;
}
