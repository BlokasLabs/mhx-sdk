/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_NOTE_TRACKER_HPP
#define MHX_NOTE_TRACKER_HPP

/// @file
/// Match releases to translated key presses even when a mapping changes mid-note.

#include <mhx/fixed_vector.hpp>
#include <mhx/midi_event.hpp>

namespace mhx
{

/// Track up to N simultaneous presses in arrival order, including repeated keys.
/// Matching uses the original port, channel and note. Each entry occupies eight bytes.
template <size_t N> class NoteTracker
{
public:
	/// The original press and the message accepted by the destination.
	struct Press
	{
		NoteOnEvent m_input;
		NoteOnEvent m_output;
	};

	/// Number of outstanding presses.
	constexpr size_t size() const
	{
		return m_presses.size();
	}

	/// Check before sending a translated Note On.
	constexpr bool full() const
	{
		return m_presses.full();
	}

	/// Register a pair of nonzero-velocity Note On messages. Returns false if either
	/// message is invalid, represents a release, or the tracker is full.
	[[nodiscard]] bool press(NoteOnEvent input, NoteOnEvent translated)
	{
		if (input.type() != MidiType::NoteOn || translated.type() != MidiType::NoteOn)
			return false;
		return m_presses.try_push_back({input, translated});
	}

	/// Find the oldest translated press matching this press, release or poly pressure.
	/// A missing match returns nullptr. Removing an entry may invalidate the pointer.
	const NoteOnEvent *find(KeyEvent input) const
	{
		const size_t i = index(input);
		return i == size() ? nullptr : &m_presses[i].m_output;
	}

	/// Inspect the oldest outstanding pair, or nullptr if empty.
	constexpr const Press *front() const
	{
		return m_presses.front();
	}

	/// Remove the oldest match after its release has been accepted.
	/// Returns false when no press matches the original key.
	bool release(KeyEvent input)
	{
		return m_presses.erase(index(input));
	}

private:
	size_t index(KeyEvent input) const
	{
		if (!input.is<KeyEvent>())
			return size();
		for (size_t i = 0; i < size(); ++i)
		{
			const auto &key = m_presses[i].m_input;
			if (key.port() == input.port() && key.channel() == input.channel() &&
				key.note() == input.note())
				return i;
		}
		return size();
	}

	FixedVector<Press, N> m_presses;
};

} // namespace mhx

#endif // MHX_NOTE_TRACKER_HPP
