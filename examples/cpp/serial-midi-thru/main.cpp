/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx.hpp>

// Forward complete MIDI messages from each serial input to the matching output.
struct Thru : mhx::MidiApp
{
	void on_start()
	{
		mhx::log::info("Forwarding each serial MIDI input to its matching output.");
	}

	void on_midi(mhx::MidiEvent event)
	{
		if (event.port() < mhx::SerialA + mhx::serial_outputs())
			m_output.send(event);
	}
};

int main()
{
	return mhx::run<Thru>();
}
