/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/midi_output.h>
#include <mhx/midi_reader.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/wait.h>
#include <errno.h>

static const int VELOCITY_LIMIT = 96;

// Echo USB A back to USB A, limiting only the attack velocity of Note On messages.
int main(void)
{
	if (!MHX_APP_USB_MIDI_INPUTS || !MHX_APP_USB_MIDI_OUTPUTS)
	{
		mhx_log_warn("The velocity limiter needs USB A input and output.");
		return 0;
	}
	mhx_log_info("Echoing USB A with Note On velocity capped at %d.", VELOCITY_LIMIT);

	mhx_usb_midi_event_reader_t reader = {.data_only = true};
	for (;;)
	{
		// The reader can have more events from the previous USB transfer.
		if (!mhx_usb_midi_reader_pending(&reader))
		{
			mhx_events_t ready = mhx_wait_forever(MHX_USB_READABLE | MHX_STOP_REQUESTED);
			if (ready & MHX_WAIT_ERROR)
				return 1;
			if (ready & MHX_STOP_REQUESTED)
				return 0;
		}

		mhx_midi_event_t event;
		int              n = mhx_usb_midi_read_event(&reader, &event, NULL);
		if (n < 0)
			return 1;
		if (!n || mhx_midi_port(&event) != MHX_USB_MIDI_PORT_A)
			continue;

		// The classifier treats Note On with zero velocity as a release.
		if (mhx_midi_classify(&event) == MHX_MIDI_NOTE_ON && event.data[2] > VELOCITY_LIMIT)
			event.data[2] = VELOCITY_LIMIT;

		// Keep the event until the USB output accepts it or the app stops.
		while ((n = mhx_midi_send_event(&event)) == -EAGAIN)
		{
			mhx_events_t ready = mhx_wait_forever(MHX_USB_WRITABLE | MHX_STOP_REQUESTED);
			if (ready & MHX_WAIT_ERROR)
				return 1;
			if (ready & MHX_STOP_REQUESTED)
				return 0;
		}
		if (n != 1)
			return 1;
	}
}
