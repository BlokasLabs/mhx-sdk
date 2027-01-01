/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx.hpp>

// Limit the attack velocity of notes on USB A. Leave releases and other messages alone.
struct VelocityLimit : mhx::MidiApp
{
	static constexpr int VELOCITY_LIMIT = 96;

	void on_start()
	{
		if (!mhx::usb_inputs() || !mhx::usb_outputs())
			mhx::log::warn("The velocity limiter needs USB A input and output.");
		else
			mhx::log::info("Echoing USB A with Note On velocity capped at %d.", VELOCITY_LIMIT);
	}

	void on_midi(mhx::NoteOnEvent note)
	{
		if (note.velocity() > VELOCITY_LIMIT)
			note.set_velocity(VELOCITY_LIMIT);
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
