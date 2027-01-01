/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx-runtime/log.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/wait.h>
#include <stdbool.h>

static const bool SWAP_A_D = MHX_APP_USB_MIDI_INPUTS >= 4 && MHX_APP_USB_MIDI_OUTPUTS >= 4;

/* In GDB, "break route_event" stops before the incoming cable is changed.
   Swap A and D if both exist, preserving CIN, padding and every other cable. */
__attribute__((noinline)) static void route_event(mhx_usb_midi_packet_t *packet)
{
	unsigned cable = mhx_usb_midi_cable(packet);
	if (!SWAP_A_D)
		return;
	if (cable == 0)
		mhx_usb_midi_set_cable(packet, 3);
	if (cable == 3)
		mhx_usb_midi_set_cable(packet, 0);
}

int main(void)
{
	if (!MHX_APP_USB_MIDI_INPUTS || !MHX_APP_USB_MIDI_OUTPUTS)
		mhx_log_warn("USB MIDI routing needs at least one input and one output.");
	else if (SWAP_A_D)
		mhx_log_info("Routing USB A to D and D to A. Other ports keep their letters.");
	else
		mhx_log_info("Forwarding USB MIDI to matching outputs without swapping ports.");

	if (!MHX_APP_USB_MIDI_INPUTS)
		return 0;
	const unsigned        outputs = MHX_APP_USB_MIDI_OUTPUTS;
	mhx_usb_midi_packet_t packets[MHX_MIDI_MAX_BATCH];
	for (;;)
	{
		mhx_events_t ready = mhx_wait_forever(MHX_USB_READABLE | MHX_STOP_REQUESTED);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
		int count = mhx_usb_midi_read(packets, MHX_MIDI_MAX_BATCH, NULL);
		if (count < 0)
			return 1;
		int routed = 0;
		for (int i = 0; i < count; ++i)
		{
			if (mhx_usb_midi_cable(&packets[i]) >= outputs)
				continue;
			route_event(&packets[i]);
			packets[routed++] = packets[i];
		}

		int sent = 0;
		while (sent < routed)
		{
			int n = mhx_usb_midi_write(&packets[sent], routed - sent);
			if (n < 0)
				return 1;
			sent += n;
			if (n)
				continue;
			ready = mhx_wait_forever(MHX_USB_WRITABLE | MHX_STOP_REQUESTED);
			if (ready & MHX_WAIT_ERROR)
				return 1;
			if (ready & MHX_STOP_REQUESTED)
				return 0;
		}
	}
}
