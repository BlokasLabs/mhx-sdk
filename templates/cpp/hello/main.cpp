/*
 * Original MHX SDK template
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 */

#include <mhx.hpp>

struct Hello : mhx::App
{
	void on_start()
	{
		mhx::set_all_usb_inputs_backpressure_us(mhx::time::ms(5));
		mhx::log::info("Hello from %s! Press the Midihub button.", MHX_APP_NAME);
	}

	void on_button_press()
	{
		mhx::log::info("Button pressed");
	}
};

int main()
{
	return mhx::run<Hello>();
}
