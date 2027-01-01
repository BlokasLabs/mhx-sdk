/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx.hpp>

// Try a single tap, a double tap and a hold. Watch the app log for the timing.
struct Buttons : mhx::App
{
	static constexpr mhx::ButtonTiming BUTTON_TIMING{
		.m_long_press_us = mhx::time::ms(600),
		.m_click_gap_us = mhx::time::ms(250)
	};

	void on_start()
	{
		mhx::log::info("Tap, double-tap or hold the Midihub button.");
	}

	void on_button_short_press()
	{
		mhx::log::info("Short press");
	}

	// Use just this callback when single and double clicks perform different actions.
	void on_button_clicks(unsigned count)
	{
		mhx::log::info("Clicks in group: %u", count);
	}

	void on_button_long_press()
	{
		mhx::log::info("Long press");
	}
};

int main()
{
	return mhx::run<Buttons>();
}
