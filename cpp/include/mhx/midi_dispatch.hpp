/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_DISPATCH_HPP
#define MHX_MIDI_DISPATCH_HPP

/// @file
/// Dispatch MIDI events to typed handlers in an app or standalone processor.

#include <mhx/midi_event.hpp>

namespace mhx
{

namespace detail
{

/// Check whether a processor accepts an event, including through a base type.
template <class Processor, class Event>
concept Handles = requires(Processor &processor, Event &event) { processor.on_midi(event); };

/// Let C++ select the most specific handler, including family and generic fallbacks.
template <class Event, class Processor> void deliver(Processor &processor, MidiEvent event)
{
	if constexpr (Handles<Processor, Event>)
	{
		Event typed;
		static_cast<MidiEvent &>(typed) = event;
		processor.on_midi(typed);
	}
}

template <class Types> struct MidiHandlers;

/// Use the same concrete event types as the checked conversions in MidiEvent.
template <class... Events> struct MidiHandlers<MidiEventTypes<Events...>>
{
	template <class Processor> static constexpr bool ANY = (Handles<Processor, Events> || ...);

	template <class Processor> static void dispatch(Processor &processor, MidiEvent event)
	{
		const auto type = event.type();
		if (((type == Events::KIND && (deliver<Events>(processor, event), true)) || ...))
			return;
		// 0xF9 and 0xFD are valid real-time bytes without dedicated event types.
		if (event.byte(0) >= 0xf8 && event.valid())
			deliver<RealtimeEvent>(processor, event);
	}
};

using Handlers = MidiHandlers<EventTypes>;

/// Whether any MIDI message can reach a handler on this processor.
template <class Processor> inline constexpr bool HANDLES_MIDI = Handlers::ANY<Processor>;

} // namespace detail

/// Call the processor's most specific matching `on_midi` overload with a copy.
/// Ignore invalid events and events without a matching overload.
template <class Processor> void dispatch(MidiEvent event, Processor &processor)
{
	detail::Handlers::dispatch(processor, event);
}

} // namespace mhx

#endif // MHX_MIDI_DISPATCH_HPP
