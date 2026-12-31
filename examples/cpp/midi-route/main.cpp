/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx.hpp>

// Swap USB A and D when both exist. Other USB messages keep their port.
struct Route : mhx::MidiApp
{
	void on_midi(mhx::MidiEvent event)
	{
		const auto port = event.port();
		if (port < mhx::UsbA || port >= mhx::UsbA + mhx::usb_outputs())
			return;

		if (mhx::usb_inputs() >= 4 && mhx::usb_outputs() >= 4)
		{
			if (port == mhx::UsbA)
				event.set_port(mhx::UsbD);
			else if (port == mhx::UsbD)
				event.set_port(mhx::UsbA);
		}
		m_output.send(event);
	}
};

int main()
{
	return mhx::run<Route>();
}
