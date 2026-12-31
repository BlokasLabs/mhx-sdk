/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx.hpp>

// Limit the attack velocity of notes on USB A. Leave releases and other messages alone.
struct VelocityLimit : mhx::MidiApp
{
	void on_midi(mhx::NoteOnEvent note)
	{
		if (note.velocity() > 96)
			note.set_velocity(96);
		forward(note);
	}

	// Each event calls one handler. This one also receives zero-velocity Note On.
	void on_midi(mhx::MidiEvent event)
	{
		forward(event);
	}

	void forward(mhx::MidiEvent event)
	{
		if (event.port() == mhx::UsbA && mhx::usb_outputs())
			m_output.send(event);
	}
};

int main()
{
	return mhx::run<VelocityLimit>();
}
