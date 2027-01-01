/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx-runtime/button.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/wait.h>

// Try a single tap, a double tap and a hold. Watch the app log for the timing.
enum
{
	LONG_PRESS_US = MHX_MS(600),
	CLICK_GAP_US  = MHX_MS(250)
};

static bool     s_timing_press;
static unsigned s_clicks;
static uint32_t s_deadline_us;

/// Finish any preceding click group before reporting a hold.
static void advance(uint32_t now_us)
{
	if ((!s_timing_press && !s_clicks) || !mhx_time_reached(now_us, s_deadline_us))
		return;
	if (s_clicks)
		mhx_log_info("Clicks in group: %u", s_clicks);
	if (s_timing_press)
		mhx_log_info("Long press");
	s_clicks = 0;
	s_timing_press = false;
}

/// Use the driver's timestamp so a queued release can still beat the hold deadline.
static void process_edge(const mhx_button_edge_t *edge)
{
	if (edge->flags & MHX_BUTTON_RESYNC)
	{
		// Lost history. Wait for a fresh press before recognizing another gesture.
		s_clicks = 0;
		s_timing_press = false;
		return;
	}

	advance(edge->time_us);
	if (edge->pressed)
	{
		s_timing_press = true;
		s_deadline_us = edge->time_us + LONG_PRESS_US;
	}
	else if (s_timing_press)
	{
		mhx_log_info("Short press");
		s_timing_press = false;
		++s_clicks;
		s_deadline_us = edge->time_us + CLICK_GAP_US;
	}
}

int main(void)
{
	mhx_log_info("Tap, double-tap or hold the Midihub button.");
	const mhx_events_t interests = MHX_BUTTON_EDGES | MHX_STOP_REQUESTED;
	for (;;)
	{
		mhx_events_t ready = s_timing_press || s_clicks ? mhx_wait(interests, s_deadline_us)
		                                                : mhx_wait_forever(interests);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;

		mhx_button_edge_t edge;
		int               n;
		while ((n = mhx_button_read_edge(&edge)) > 0)
			process_edge(&edge);
		if (n < 0)
			return 1;
		advance(mhx_time_loop_us());
	}
}
