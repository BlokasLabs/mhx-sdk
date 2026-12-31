/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/midi_codec.h>
#include "midi_internal.h"

_Static_assert(sizeof(mhx_usb_midi_packet_t) == 4, "USB MIDI packet size");

int mhx_usb_midi_encode(const mhx_midi_event_t *event, mhx_usb_midi_packet_t *packet)
{
	unsigned length = mhx_midi_length(event);
	if (!length || !packet || mhx_midi_port(event) < MHX_USB_MIDI_PORT_A)
		return -1;
	unsigned cable = mhx_midi_port(event) - MHX_USB_MIDI_PORT_A;
	unsigned cin = event->header & 7;
	if (cin == CHANNEL)
		cin = event->data[0] >> 4;
	else if (cin == SINGLE_BYTE)
		cin = 0xf;
	packet->header = (uint8_t)((cable << 4) | cin);
	for (unsigned i = 0; i < 3; ++i)
		packet->data[i] = i < length ? event->data[i] : 0;
	return 0;
}

/// Consume one non-real-time byte for a single source. Keep channel running status across
/// messages and emit SysEx in three-byte fragments or at `0xF7`.
///
/// @return `1` if an event completed or `0` for an incomplete or ignored byte.
static int decode_message(
	mhx_midi_stream_decoder_t *port,
	uint8_t                    source,
	uint8_t                    byte,
	mhx_midi_event_t          *event
)
{
	if (port->status == 0xf0 && (byte < 0x80 || byte == 0xf7))
	{
		port->data[port->used++] = byte;
		if (byte != 0xf7 && port->used < 3)
			return 0;
		*event = mhx_midi_sysex(source, port->data, port->used);
		if (byte == 0xf7)
			port->status = 0;
		port->used = 0;
		return 1;
	}

	if (byte >= 0x80)
	{
		/* A fresh status supersedes an unfinished message. F4/F5 are
		   undefined. F6 and standalone F7 complete immediately. */
		port->status = byte <= 0xf3 ? byte : 0;
		port->data[0] = byte;
		port->used = port->status ? 1 : 0;
		if (byte != 0xf6 && byte != 0xf7)
			return 0;
		*event = make_event(source, COMMON_OR_END, byte, 0, 0);
		return 1;
	}

	unsigned status = port->status;
	if (!status)
		return 0;
	if (!port->used)
		port->used = 1; /* Supply the omitted running status. */
	bool short_message = (status >= 0xc0 && status < 0xe0) || status == 0xf1 || status == 0xf3;
	port->data[port->used++] = byte;
	if (!short_message && port->used < 3)
		return 0;
	unsigned shape = CHANNEL;
	if (status >= 0xf1)
	{
		shape = short_message ? COMMON_2 : COMMON_3;
		port->status = 0;
	}
	*event = make_event(source, shape, status, port->data[1], short_message ? 0 : port->data[2]);
	port->used = 0; /* Retain channel status, but the next message has not started yet. */
	return 1;
}

/// Decode one byte while tracking message boundaries on the source clock. Real-time bytes
/// complete independently of an interrupted message.
///
/// @param timestamp_us Observation time of this byte. Required when `timing` is requested.
/// @param[out] timing Optional first and last observation times, written only on completion.
/// @return `1` for an event, `0` for no event or `-1` if timing was requested for a continuation
/// without a timed start.
static int decode_byte(
	mhx_midi_stream_decoder_t *port,
	uint8_t                    source,
	uint8_t                    byte,
	mhx_midi_event_t          *event,
	const uint32_t            *timestamp_us,
	mhx_midi_timing_t         *timing
)
{
	/* Real-time bytes interrupt any message without changing its start time. */
	if (byte >= 0xf8)
	{
		*event = make_event(source, SINGLE_BYTE, byte, 0, 0);
		if (timing)
			*timing = (mhx_midi_timing_t){*timestamp_us, *timestamp_us};
		return 1;
	}

	/* An untimed byte breaks the timing chain for a partial message.
	   Ordinary data-only streams can skip all start/end bookkeeping. */
	if (!timestamp_us)
	{
		port->timed = false;
		return decode_message(port, source, byte, event);
	}

	/* A fresh status supersedes a partial message, except for SysEx EOX.
	   With running status and subsequent SysEx fragments, start at the
	   first actual data byte. A zero timestamp is an ordinary observation. */
	bool continuation = byte < 0x80 || (byte == 0xf7 && port->status == 0xf0);
	if (!port->used || !continuation)
	{
		port->timed = true;
		port->first_us = *timestamp_us;
	}
	else if (timing && !port->timed)
	{
		return -1;
	}
	int n = decode_message(port, source, byte, event);
	if (n && timing)
		*timing = (mhx_midi_timing_t){port->first_us, *timestamp_us};
	return n;
}

int mhx_serial_midi_decode(
	mhx_serial_midi_decoder_t     *decoder,
	const mhx_serial_midi_input_t *item,
	mhx_midi_event_t              *event,
	const uint32_t                *timestamp_us,
	mhx_midi_timing_t             *timing
)
{
	if (!decoder || !item || !event || (timing && !timestamp_us) ||
		item->source > MHX_SERIAL_MIDI_PORT_D)
		return -1;
	mhx_midi_stream_decoder_t *port = &decoder->ports[item->source - MHX_SERIAL_MIDI_PORT_A];
	if (item->flags & MHX_SERIAL_MIDI_GAP_BEFORE)
		*port = (mhx_midi_stream_decoder_t){0};
	return decode_byte(port, item->source, item->byte, event, timestamp_us, timing);
}

int mhx_usb_midi_decode(
	mhx_usb_midi_decoder_t      *decoder,
	uint32_t                     generation,
	const mhx_usb_midi_packet_t *packet,
	mhx_midi_event_t             events[3],
	const uint32_t              *timestamp_us,
	mhx_midi_timing_t            timing[3]
)
{
	if (!decoder || !packet || !events || (timing && !timestamp_us))
		return -1;
	unsigned length = mhx_usb_midi_length(packet);
	if (!length)
		return -1;
	if (decoder->generation != generation)
		*decoder = (mhx_usb_midi_decoder_t){.generation = generation};
	unsigned cable = mhx_usb_midi_cable(packet);
	unsigned count = 0;
	for (unsigned i = 0; i < length; ++i)
	{
		int n = decode_byte(
			&decoder->cables[cable],
			MHX_USB_MIDI_PORT_A + cable,
			packet->data[i],
			&events[count],
			timestamp_us,
			timing ? &timing[count] : NULL
		);
		if (n < 0)
			return n;
		count += n;
	}
	return (int)count;
}
