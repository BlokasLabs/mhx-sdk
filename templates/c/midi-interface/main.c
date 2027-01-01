/*
 * Original MHX SDK template
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <mhx/midi_output.h>
#include <mhx/midi_reader.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/serial_midi.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/wait.h>

enum
{
	EVENT_BUDGET = 8
};

static mhx_usb_midi_event_reader_t    s_usb_reader;
static mhx_serial_midi_event_reader_t s_serial_midi_reader;
static mhx_midi_event_t               s_to_serial_midi;
static mhx_usb_midi_packet_t          s_to_usb[EVENT_BUDGET];
static bool                           s_serial_midi_pending;
static unsigned                       s_usb_next, s_usb_count;

static mhx_events_t serial_midi_output_interest(void)
{
	unsigned port = mhx_midi_port(&s_to_serial_midi);
	return mhx_midi_length(&s_to_serial_midi) == 1 ? MHX_SERIAL_MIDI_BYTE_WRITABLE(port)
	                                               : MHX_SERIAL_MIDI_WRITABLE(port);
}

static int usb_to_serial_midi(void)
{
	for (unsigned i = 0; i < EVENT_BUDGET; ++i)
	{
		if (!s_serial_midi_pending)
		{
			int n = mhx_usb_midi_read_event(&s_usb_reader, &s_to_serial_midi, NULL);
			if (n <= 0)
				return n;

			unsigned index = mhx_midi_port(&s_to_serial_midi) - MHX_USB_MIDI_PORT_A;
			if (index >= MHX_SERIAL_MIDI_OUTPUTS)
				continue;
			mhx_midi_set_port(&s_to_serial_midi, MHX_SERIAL_MIDI_PORT_A + index);
			s_serial_midi_pending = true;
		}
		int n = mhx_midi_send_event(&s_to_serial_midi);
		if (n == -EAGAIN)
			return 0;
		if (n < 0)
			return -1;
		s_serial_midi_pending = false;
	}
	return 0;
}

static int serial_midi_to_usb(void)
{
	const unsigned outputs = MHX_APP_USB_MIDI_OUTPUTS;

	if (s_usb_next == s_usb_count)
	{
		s_usb_next = s_usb_count = 0;
		for (unsigned i = 0; i < EVENT_BUDGET; ++i)
		{
			mhx_midi_event_t event;
			int              n = mhx_serial_midi_read_event(&s_serial_midi_reader, &event, NULL);
			if (n < 0)
				return n;
			if (!n)
				break;
			unsigned index = mhx_midi_port(&event) - MHX_SERIAL_MIDI_PORT_A;
			if (index >= outputs)
				continue;
			mhx_midi_set_port(&event, MHX_USB_MIDI_PORT_A + index);
			if (mhx_usb_midi_encode(&event, &s_to_usb[s_usb_count]) < 0)
				return -1;
			++s_usb_count;
		}
	}
	if (!s_usb_count)
		return 0;
	int n = mhx_usb_midi_write(s_to_usb + s_usb_next, s_usb_count - s_usb_next);
	if (n < 0)
		return n;
	s_usb_next += n;
	return 0;
}

int main(void)
{
	if (!MHX_APP_USB_MIDI_INPUTS && !MHX_APP_USB_MIDI_OUTPUTS)
		mhx_log_warn("The MIDI interface needs at least one USB MIDI port.");
	else
		mhx_log_info("Bridging USB and serial MIDI ports with matching letters.");
	for (;;)
	{
		bool         usb_pending = s_usb_next < s_usb_count;
		mhx_events_t from_usb = s_serial_midi_pending ? serial_midi_output_interest()
		                                              : MHX_USB_READABLE;
		mhx_events_t from_serial_midi = usb_pending ? MHX_USB_WRITABLE : MHX_SERIAL_MIDI_READABLE;
		if (!MHX_APP_USB_MIDI_INPUTS)
			from_usb = 0;
		if (!MHX_APP_USB_MIDI_OUTPUTS)
			from_serial_midi = 0;
		mhx_events_t mask = from_usb | from_serial_midi | MHX_STOP_REQUESTED;

		bool usb_buffered = !s_serial_midi_pending && mhx_usb_midi_reader_pending(&s_usb_reader);
		bool serial_buffered = !usb_pending &&
		                       mhx_serial_midi_reader_pending(&s_serial_midi_reader);
		mhx_events_t ready = usb_buffered || serial_buffered ? mhx_poll(mask)
		                                                     : mhx_wait_forever(mask);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
		if ((usb_buffered || (ready & from_usb)) && usb_to_serial_midi() < 0)
			return 1;
		if ((serial_buffered || (ready & from_serial_midi)) && serial_midi_to_usb() < 0)
			return 1;
	}
}
