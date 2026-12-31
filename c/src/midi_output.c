/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/midi_output.h>
#include <mhx/midi_codec.h>
#include <mhx-runtime/serial_midi.h>
#include <mhx-runtime/usb_midi.h>
#include <errno.h>

// Only channel and real-time events are eligible for output transformations.
static int send_serial(
	const mhx_midi_event_t *event,
	unsigned                length,
	const uint32_t         *at_us,
	unsigned                flags
)
{
	unsigned port = mhx_midi_port(event);
	uint8_t  status = event->data[0];
	if ((status >= 0x80 && status < 0xf0) || status >= 0xf8)
		return mhx_serial_midi_write_message(port, event->data, length, at_us, flags);
	if (at_us)
		return mhx_serial_midi_write_at(port, event->data, length, *at_us, flags);
	return mhx_serial_midi_write_atomic(port, event->data, length);
}

int mhx_serial_midi_send_event(const mhx_midi_event_t *event)
{
	unsigned length = mhx_midi_length(event);
	if (!length || mhx_midi_port(event) > MHX_SERIAL_MIDI_PORT_D)
		return -1;
	int n = send_serial(event, length, NULL, 0);
	return n > 0 ? 1 : n;
}

int mhx_midi_send_event(const mhx_midi_event_t *event)
{
	if (!event)
		return -1;
	if (mhx_midi_port(event) <= MHX_SERIAL_MIDI_PORT_D)
		return mhx_serial_midi_send_event(event);
	mhx_usb_midi_packet_t packet;
	if (mhx_usb_midi_encode(event, &packet) < 0)
		return -1;
	int n = mhx_usb_midi_write(&packet, 1);
	return n ? n : -EAGAIN;
}

int mhx_midi_send_event_at(const mhx_midi_event_t *event, uint32_t at_us, unsigned flags)
{
	if (!event || (flags && flags != MHX_MIDI_TX_PRIORITY && flags != MHX_MIDI_TX_PROTECTED))
		return -EINVAL;
	unsigned port = mhx_midi_port(event);
	if (port <= MHX_SERIAL_MIDI_PORT_D)
	{
		unsigned length = mhx_midi_length(event);
		if (!length)
			return -EINVAL;
		int n = send_serial(event, length, &at_us, flags);
		return n > 0 ? 1 : n;
	}
	mhx_usb_midi_packet_t packet;
	if (mhx_usb_midi_encode(event, &packet) < 0)
		return -EINVAL;
	return mhx_usb_midi_write_at(&packet, 1, at_us, flags);
}
