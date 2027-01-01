/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx-runtime/log.h>
#include <mhx-runtime/serial_midi.h>
#include <mhx-runtime/wait.h>

int main(void)
{
	mhx_log_info("Forwarding each serial MIDI input to its matching output.");
	mhx_serial_midi_input_t items[64];
	for (;;)
	{
		mhx_events_t ready = mhx_wait_forever(MHX_SERIAL_MIDI_READABLE | MHX_STOP_REQUESTED);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
		int count = mhx_serial_midi_read(items, sizeof(items) / sizeof(items[0]), NULL);
		if (count < 0)
			return 1;

		for (int i = 0; i < count; ++i)
		{
			unsigned port = items[i].source;
			for (;;)
			{
				int sent = mhx_serial_midi_write(port, &items[i].byte, 1);
				if (sent < 0)
					return 1;
				if (sent)
					break;
				ready = mhx_wait_forever(MHX_SERIAL_MIDI_BYTE_WRITABLE(port) | MHX_STOP_REQUESTED);
				if (ready & MHX_WAIT_ERROR)
					return 1;
				if (ready & MHX_STOP_REQUESTED)
					return 0;
			}
		}
	}
}
