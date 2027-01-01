/*
 * Original MHX SDK template
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 */

#include <mhx/midi_output.h>
#include <mhx/midi_reader.h>
#include <mhx-runtime/button.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/wait.h>
#include <errno.h>
#include <string.h>

static const int OCTAVES[] = {-1, -2, 1, 0};

typedef struct
{
	uint8_t port, channel, key, pitch;
} press_t;

static press_t  s_held[128];
static unsigned s_count, s_step;

static bool transpose(mhx_midi_event_t *event)
{
	uint8_t port = mhx_midi_port(event);
	if (port >= MHX_USB_MIDI_PORT_A + MHX_APP_USB_MIDI_OUTPUTS)
		return false;

	mhx_midi_type_t type = mhx_midi_classify(event);
	if (type != MHX_MIDI_NOTE_ON && type != MHX_MIDI_NOTE_OFF && type != MHX_MIDI_POLY_AFTERTOUCH)
		return true; // Pass all other MIDI messages through unchanged.

	uint8_t channel = mhx_midi_channel(event);
	uint8_t key = event->data[1];
	if (type == MHX_MIDI_NOTE_ON)
	{
		int pitch = key + 12 * OCTAVES[s_step];
		if (pitch < 0 || pitch > 127 || s_count == sizeof(s_held) / sizeof(s_held[0]))
			return false;
		s_held[s_count++] = (press_t){port, channel, key, pitch};
		event->data[1] = pitch;
		return true;
	}

	// Releases and polyphonic aftertouch follow the oldest matching press.
	for (unsigned i = 0; i < s_count; ++i)
	{
		press_t *press = &s_held[i];
		if (press->port != port || press->channel != channel || press->key != key)
			continue;
		event->data[1] = press->pitch;
		if (type == MHX_MIDI_NOTE_OFF)
		{
			--s_count;
			memmove(press, press + 1, (s_count - i) * sizeof(*press));
		}
		return true;
	}
	return false;
}

static mhx_serial_midi_event_reader_t s_serial = {.data_only = true};
static mhx_usb_midi_event_reader_t    s_usb = {.data_only = true};

// Keep a blocked event on its own transport so the other can keep playing.
typedef struct
{
	mhx_midi_event_t event;
	mhx_events_t     blocked;
} output_t;

static int process(output_t *out, bool usb)
{
	if (!out->blocked)
	{
		int n = usb ? mhx_usb_midi_read_event(&s_usb, &out->event, NULL)
		            : mhx_serial_midi_read_event(&s_serial, &out->event, NULL);
		if (n <= 0)
			return n;
		if (!transpose(&out->event))
			return 0;
	}
	int n = mhx_midi_send_event(&out->event);
	if (n == -EAGAIN)
	{
		unsigned port = mhx_midi_port(&out->event);
		if (usb)
			out->blocked = MHX_USB_WRITABLE;
		else if (mhx_midi_length(&out->event) == 1)
			out->blocked = MHX_SERIAL_MIDI_BYTE_WRITABLE(port);
		else
			out->blocked = MHX_SERIAL_MIDI_WRITABLE(port);
		return 0;
	}
	out->blocked = 0;
	return n;
}

int main(void)
{
	output_t serial = {0}, usb = {0};
	mhx_log_info("Octave shift is %d. Press the button to change it.", OCTAVES[s_step]);
	for (;;)
	{
		mhx_events_t from_serial = serial.blocked ? serial.blocked : MHX_SERIAL_MIDI_READABLE;
		mhx_events_t from_usb = usb.blocked ? usb.blocked : MHX_USB_READABLE;
		if (!MHX_APP_USB_MIDI_INPUTS)
			from_usb = 0;
		mhx_events_t mask = from_serial | from_usb | MHX_BUTTON_EDGES | MHX_STOP_REQUESTED;
		bool         serial_pending = !serial.blocked && mhx_serial_midi_reader_pending(&s_serial);
		bool         usb_pending = !usb.blocked && mhx_usb_midi_reader_pending(&s_usb);
		mhx_events_t ready = serial_pending || usb_pending ? mhx_poll(mask)
		                                                   : mhx_wait_forever(mask);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;

		mhx_button_edge_t edge;
		while (mhx_button_read_edge(&edge) > 0)
		{
			if (edge.pressed && !(edge.flags & MHX_BUTTON_RESYNC))
			{
				s_step = (s_step + 1) % (sizeof(OCTAVES) / sizeof(OCTAVES[0]));
				mhx_log_info("Octave shift is now %d.", OCTAVES[s_step]);
			}
		}

		if ((serial_pending || (ready & from_serial)) && process(&serial, false) < 0)
			return 1;
		if ((usb_pending || (ready & from_usb)) && process(&usb, true) < 0)
			return 1;
	}
}
