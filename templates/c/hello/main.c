/*
 * Original MHX SDK template
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 */

#include <mhx-runtime/button.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/wait.h>

int main(void)
{
	if (MHX_APP_USB_MIDI_INPUTS && mhx_usb_midi_set_all_inputs_backpressure_us(MHX_MS(5)))
		return 1;
	mhx_log_info("Hello from %s! Press the Midihub button.", MHX_APP_NAME);
	for (;;)
	{
		mhx_events_t ready = mhx_wait_forever(MHX_BUTTON_EDGES | MHX_STOP_REQUESTED);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
		mhx_button_edge_t edge;
		while (mhx_button_read_edge(&edge) > 0)
		{
			if (edge.pressed && !(edge.flags & MHX_BUTTON_RESYNC))
				mhx_log_info("Button pressed");
		}
	}
}
