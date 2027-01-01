/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <errno.h>
#include <mhx/midi_output.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/serial_midi.h>
#include <mhx-runtime/wait.h>

/* MIDI Clock sends 24 pulses per quarter note. At 125 BPM each pulse
   is exactly 20 ms apart, well within the 25 ms scheduling window. */
enum
{
	OUTPUT    = MHX_SERIAL_MIDI_PORT_A,
	PERIOD_US = MHX_MS(20),
	LEAD_US   = MHX_MS(5)
};

static bool s_started;

void mhx_on_exit(void)
{
	if (!s_started)
		return;
	/* Nothing is scheduled more than LEAD_US ahead. Place Stop after the
	   last queued pulse and let the OS drain the output after we return. */
	const mhx_midi_event_t stop = mhx_midi_stop(OUTPUT);
	(void)mhx_midi_send_event_at(&stop, mhx_time_now_us() + LEAD_US, 0);
}

int main(void)
{
	const uint8_t position[] = {0xf2, 0, 0};
	const uint8_t start = 0xfa, tick = 0xf8;
	uint32_t      next;

	/* Queue the transport startup all at once. The protected Song Position
	   Pointer wins the tie with Start. Leave 2 ms for both to reach the wire
	   before the first Clock (four bytes take 1.28 ms at standard speed). */
	for (;;)
	{
		next = mhx_time_now_us() + LEAD_US;
		const mhx_serial_midi_tx_group_t groups[] = {
			{position, sizeof(position), next - MHX_MS(2), OUTPUT, MHX_MIDI_TX_PROTECTED},
			{&start, 1, next - MHX_MS(2), OUTPUT, MHX_MIDI_TX_PRIORITY},
			{&tick, 1, next, OUTPUT, MHX_MIDI_TX_PRIORITY}
		};
		int n = mhx_serial_midi_writev_at(groups, sizeof(groups) / sizeof(groups[0]));
		if (n >= 0)
			break;
		if (n != -EAGAIN)
			return 1;
		mhx_events_t ready = mhx_wait_forever(MHX_SERIAL_MIDI_TX_IDLE(OUTPUT) | MHX_STOP_REQUESTED);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
	}
	s_started = true;
	mhx_log_info("Sending MIDI Clock at 125 BPM on serial output A.");

	const mhx_midi_event_t clock = mhx_midi_clock(OUTPUT);
	for (;;)
	{
		next += PERIOD_US;
		mhx_events_t ready = mhx_wait(MHX_STOP_REQUESTED, next - LEAD_US);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
		while (!mhx_time_reached(mhx_time_loop_us(), next))
		{
			int n = mhx_midi_send_event_at(&clock, next, MHX_MIDI_TX_PRIORITY);
			if (n == 1)
				break;
			if (n != -EAGAIN)
				return 1;
			ready = mhx_wait(MHX_SERIAL_MIDI_BYTE_WRITABLE(OUTPUT) | MHX_STOP_REQUESTED, next);
			if (ready & MHX_WAIT_ERROR)
				return 1;
			if (ready & MHX_STOP_REQUESTED)
				return 0;
		}
		/* If a full queue or a debugger pause cost us pulses, skip those
		   slots without shifting the phase or sending a burst of clocks. */
		uint32_t now = mhx_time_loop_us();
		if (mhx_time_reached(now, next))
			next += (now - next) / PERIOD_US * PERIOD_US;
	}
}
