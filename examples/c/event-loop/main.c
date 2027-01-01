/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <mhx-runtime/button.h>
#include <mhx-runtime/console.h>
#include <mhx-runtime/log.h>
#include <mhx/midi_output.h>
#include <mhx/midi_reader.h>
#include <mhx-runtime/serial_midi.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/time.h>
#include <mhx-runtime/wait.h>

enum
{
	EVENT_BUDGET = 8,
	PERIOD_US    = MHX_MS(10)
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
			/* Bridge only the letters present on both transports. */
			unsigned index = mhx_midi_port(&s_to_serial_midi) - MHX_USB_MIDI_PORT_A;
			if (index >= MHX_SERIAL_MIDI_PORT_COUNT)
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
	/* Drain any unsent suffix before starting another batch. */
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

static uint32_t s_heartbeat, s_late_us, s_max_us;
static unsigned s_presses, s_releases, s_resyncs;
static uint32_t s_edge_us;
static bool     s_report_requested;
static char     s_report[192];
static size_t   s_report_size, s_report_sent;

static int report_status(void)
{
	/* Keep the unsent suffix; multiple requests while stalled share one fresh report. */
	if (s_report_requested && s_report_sent == s_report_size)
	{
		int n = snprintf(
			s_report,
			sizeof(s_report),
			"heartbeat=%lu late_us=%lu max_us=%lu button=%s down=%u up=%u resync=%u edge_us=%lu\r\n",
			(unsigned long)s_heartbeat,
			(unsigned long)s_late_us,
			(unsigned long)s_max_us,
			mhx_button_pressed() ? "down" : "up",
			s_presses,
			s_releases,
			s_resyncs,
			(unsigned long)s_edge_us
		);
		if (n < 0 || (size_t)n >= sizeof(s_report))
			return -1;
		s_report_size = (size_t)n;
		s_report_sent = 0;
		s_report_requested = false;
	}
	int n = mhx_console_try_write(s_report + s_report_sent, s_report_size - s_report_sent);
	if (n < 0)
		return -1;
	s_report_sent += (size_t)n;
	return 0;
}

int main(void)
{
	/* This bridge routes immediately. Skip timestamp capture and prefetch.
	   The loop clock is independent. */
	if (mhx_serial_midi_set_rx_timestamps(false) ||
		(MHX_APP_USB_MIDI_INPUTS && mhx_usb_midi_set_rx_timestamps(false)))
		return 1;
	s_serial_midi_reader.data_only = s_usb_reader.data_only = true;
	mhx_log_info("Bridging USB and serial MIDI. Run 'mhx console' for timing and button activity.");
	uint32_t next = mhx_time_loop_us() + PERIOD_US;
	bool     console_open = mhx_console_open();
	s_report_requested = console_open;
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
		mhx_events_t mask = from_usb | from_serial_midi | MHX_BUTTON_EDGES | MHX_CONSOLE_CHANGED |
		                    MHX_CONSOLE_READABLE | MHX_STOP_REQUESTED;
		if (console_open && (s_report_requested || s_report_sent < s_report_size))
			mask |= MHX_CONSOLE_WRITABLE;

		/* Poll if a reader still holds input after emptying a device queue. */
		bool usb_buffered = !s_serial_midi_pending && mhx_usb_midi_reader_pending(&s_usb_reader);
		bool serial_midi_buffered = !usb_pending &&
		                            mhx_serial_midi_reader_pending(&s_serial_midi_reader);
		bool poll = usb_buffered || serial_midi_buffered;
		mhx_events_t ready = poll ? mhx_poll(mask) : mhx_wait(mask, next);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;

		uint32_t now = mhx_time_loop_us();
		if (mhx_time_reached(now, next))
		{
			s_late_us = now - next;
			if (s_late_us > s_max_us)
				s_max_us = s_late_us;
			uint32_t beats = 1u + s_late_us / PERIOD_US;
			s_heartbeat += beats;
			next += beats * PERIOD_US;
		}
		if ((ready & from_usb) || usb_buffered)
		{
			if (usb_to_serial_midi() < 0)
				return 1;
		}
		if ((ready & from_serial_midi) || serial_midi_buffered)
		{
			if (serial_midi_to_usb() < 0)
				return 1;
		}
		if (ready & MHX_CONSOLE_CHANGED)
		{
			console_open = mhx_console_open();
			s_report_size = s_report_sent = 0;
			s_report_requested = console_open;
		}
		if (ready & MHX_BUTTON_EDGES)
		{
			mhx_button_edge_t edge;
			int               n;
			while ((n = mhx_button_read_edge(&edge)) > 0)
			{
				s_edge_us = edge.time_us;
				if (edge.flags & MHX_BUTTON_RESYNC)
					++s_resyncs;
				else if (edge.pressed)
				{
					++s_presses;
					mhx_log_info("Button press %u", s_presses);
				}
				else
					++s_releases;
				s_report_requested = true;
			}
			if (n < 0)
				return 1;
		}
		if (ready & MHX_CONSOLE_READABLE)
		{
			char keys[16];
			int  n = mhx_console_try_read(keys, sizeof(keys));
			if (n < 0)
				return 1;
			for (int i = 0; i < n; ++i)
				if (keys[i] == 's' || keys[i] == '?')
					s_report_requested = true;
		}
		if (console_open && (ready & MHX_CONSOLE_WRITABLE) && report_status() < 0)
			return 1;
	}
}
