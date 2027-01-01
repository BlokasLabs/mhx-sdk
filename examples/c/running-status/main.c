/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/midi_output.h>
#include <mhx-runtime/button.h>
#include <mhx-runtime/console.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/serial_midi.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/wait.h>

enum
{
	OUTPUT = MHX_SERIAL_MIDI_PORT_A
};

/// Wait for a button press or a lowercase r on the console. A stop cancels the demo.
static int wait_for_trigger(void)
{
	for (;;)
	{
		mhx_events_t ready = mhx_wait_forever(
			MHX_BUTTON_EDGES | MHX_CONSOLE_READABLE | MHX_STOP_REQUESTED
		);
		if (ready & MHX_WAIT_ERROR)
			return -1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
		if (ready & MHX_BUTTON_EDGES)
		{
			mhx_button_edge_t edge;
			int               n;
			while ((n = mhx_button_read_edge(&edge)) > 0)
				if (edge.pressed && !(edge.flags & MHX_BUTTON_RESYNC))
					return 1;
			if (n < 0)
				return -1;
		}
		if (ready & MHX_CONSOLE_READABLE)
		{
			char ch;
			int  n = mhx_console_try_read(&ch, 1);
			if (n < 0)
				return -1;
			if (n && ch == 'r')
				return 1;
		}
	}
}

/// Send six Control Changes on channel 1, with two interleaved Clock bytes.
/// The wire carries B0 10 01 10 02 F8 10 03 10 04 F8 10 05 10 06.
static unsigned run_demo(void)
{
	mhx_serial_midi_state_t state;
	if (mhx_serial_midi_tx_set_flags(OUTPUT, MHX_SERIAL_MIDI_TX_RUNNING_STATUS) ||
		mhx_serial_midi_get_state(OUTPUT, &state) ||
		(MHX_APP_USB_MIDI_INPUTS && mhx_usb_midi_set_all_inputs_backpressure_us(MHX_MS(5))))
		return __LINE__;
	if (state.isolated)
		mhx_log_info("running-status READY");
	else
	{
		mhx_log_info("running-status READY. Press the button or type r in 'mhx console'.");
		int trigger = wait_for_trigger();
		if (trigger <= 0)
			return trigger < 0 ? __LINE__ : 0;
	}

	// Send the first status explicitly. Real-time bytes leave running status intact.
	const mhx_midi_event_t tick = mhx_midi_clock(OUTPUT);
	mhx_midi_event_t       cc = mhx_midi_control_change(OUTPUT, 0, 0x10, 1);
	if (mhx_midi_send_event(&cc) != 1)
		return __LINE__;
	cc.data[2] = 2;
	if (mhx_midi_send_event(&cc) != 1 || mhx_midi_send_event(&tick) != 1)
		return __LINE__;
	cc.data[2] = 3;
	if (mhx_midi_send_event(&cc) != 1)
		return __LINE__;

	// Submit the last change first. Transmission order determines the status.
	uint32_t now = mhx_time_now_us();
	cc.data[2] = 6;
	if (mhx_midi_send_event_at(&cc, now + MHX_MS(21), 0) != 1)
		return __LINE__;
	cc.data[2] = 4;
	if (mhx_midi_send_event_at(&cc, now + MHX_MS(12), MHX_MIDI_TX_PROTECTED) != 1)
		return __LINE__;
	if (mhx_midi_send_event_at(&tick, now + MHX_MS(15), MHX_MIDI_TX_PRIORITY) != 1)
		return __LINE__;
	cc.data[2] = 5;
	if (mhx_midi_send_event_at(&cc, now + MHX_MS(18), 0) != 1)
		return __LINE__;
	if (mhx_serial_midi_drain(OUTPUT, now + MHX_MS(40)))
		return __LINE__;
	mhx_log_info("running-status SENT");
	return 0;
}

int main(void)
{
	unsigned line = run_demo();
	if (line)
		mhx_log_error("running-status FAIL line %u", line);
	if (!mhx_stop_requested())
		mhx_wait_forever(MHX_STOP_REQUESTED);
	return line ? 1 : 0;
}
