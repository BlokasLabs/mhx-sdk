/*
 * Original MHX SDK template
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 */

#include <mhx.hpp>
#include <mhx/note_tracker.hpp>

struct OctaveDown : mhx::MidiApp
{
	static constexpr int OCTAVES[] = {-1, -2, 1, 0};

	mhx::NoteTracker<128> m_held;
	unsigned              m_step = 0;

	void on_start()
	{
		mhx::log::info("Octave shift is %d. Press the button to change it.", OCTAVES[m_step]);
	}

	void on_button_press()
	{
		m_step = (m_step + 1) % (sizeof(OCTAVES) / sizeof(OCTAVES[0]));
		mhx::log::info("Octave shift is now %d.", OCTAVES[m_step]);
	}

	void on_midi(mhx::NoteOnEvent input)
	{
		const int note = input.note() + 12 * OCTAVES[m_step];
		if (note < 0 || note > 127 || m_held.full())
			return;

		auto output = input; // Keep the same serial or USB port and channel.
		output.set_note(note);
		if (m_output.send(output) == mhx::WriteResult::Accepted)
			(void)m_held.press(input, output);
	}

	// Releases and polyphonic aftertouch follow the pitch that actually played.
	void on_midi(mhx::KeyEvent input)
	{
		auto *press = m_held.find(input);
		if (!press)
			return;
		auto output = input;
		output.set_note(press->note());
		auto result = m_output.send(output);
		if (result == mhx::WriteResult::Accepted && input.is<mhx::NoteOffEvent>())
			m_held.release(input);
	}

	void on_midi(mhx::MidiEvent event)
	{
		m_output.send(event);
	}
};

int main()
{
	return mhx::run<OctaveDown>();
}
