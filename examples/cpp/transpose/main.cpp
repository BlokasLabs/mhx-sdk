/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx.hpp>
#include <mhx/note_tracker.hpp>

// Send notes from USB A back to USB A. Toggle an octave up with the button.
// Held notes keep their original pitch. Notes above 115 stay in range unchanged.
struct Transpose : mhx::MidiApp
{
	mhx::NoteTracker<128> m_held;
	bool                  m_octave_up = false;

	void on_start()
	{
		if (!mhx::usb_inputs() || !mhx::usb_outputs())
			mhx::log::warn("Transpose needs USB A input and output.");
		else
			mhx::log::info("Play notes on USB A. Press the button to shift them up an octave.");
	}

	void on_button_press()
	{
		m_octave_up = !m_octave_up;
		mhx::log::info(m_octave_up ? "Transpose +12" : "Transpose 0");
	}

	void on_midi(mhx::NoteOnEvent event)
	{
		if (event.port() != mhx::UsbA || !mhx::usb_outputs())
			return;
		// Avoid starting a note whose release we cannot track.
		if (m_held.full() && !release_all())
			return;
		auto translated = event;
		if (m_octave_up && event.note() <= 115)
			translated.set_note(event.note() + 12);
		if (m_output.send(translated) == mhx::WriteResult::Accepted)
			(void)m_held.press(event, translated);
	}

	void on_midi(mhx::NoteOffEvent event)
	{
		if (auto *press = m_held.find(event))
		{
			auto release = event;
			release.set_note(press->note());
			if (m_output.send(release) == mhx::WriteResult::Accepted)
				m_held.release(event);
		}
	}

	void on_midi(mhx::PolyAftertouchEvent event)
	{
		if (auto *press = m_held.find(event))
		{
			event.set_note(press->note());
			m_output.send(event);
		}
	}

	void on_midi_gap(uint32_t ports)
	{
		if (ports & (1u << mhx::UsbA))
			release_all();
	}

	void on_stop()
	{
		release_all();
	}

	bool release_all()
	{
		while (auto *press = m_held.front())
		{
			const auto       &note = press->m_output;
			mhx::NoteOffEvent release(note.port(), note.channel(), note.note());
			if (m_output.send(release) != mhx::WriteResult::Accepted)
				return false;
			m_held.release(press->m_input);
		}
		return true;
	}
};

int main()
{
	return mhx::run<Transpose>();
}
