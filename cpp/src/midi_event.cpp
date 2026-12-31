/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/midi_event.hpp>
#include "midi_internal.h"

namespace mhx
{

static_assert(static_cast<unsigned>(SerialA) == MHX_SERIAL_MIDI_PORT_A);
static_assert(static_cast<unsigned>(SerialD) == MHX_SERIAL_MIDI_PORT_D);
static_assert(static_cast<unsigned>(UsbA) == MHX_USB_MIDI_PORT_A);
static_assert(static_cast<unsigned>(UsbP) == MHX_USB_MIDI_PORT_P);
static_assert(sizeof(MidiEvent) == sizeof(mhx_midi_event_t));

uint8_t MidiEvent::length() const
{
	const auto event = __builtin_bit_cast(mhx_midi_event_t, *this);
	return mhx_midi_length(&event);
}

MidiType MidiEvent::type() const
{
	const auto event = __builtin_bit_cast(mhx_midi_event_t, *this);
	// Keep the public C++ header independent of the C enum.
	static constexpr MidiType TYPES[] = {
		MidiType::Unknown,
		MidiType::NoteOn,
		MidiType::NoteOff,
		MidiType::PolyAftertouch,
		MidiType::ControlChange,
		MidiType::ProgramChange,
		MidiType::ChannelPressure,
		MidiType::PitchBend,
		MidiType::SysEx,
		MidiType::TimeCode,
		MidiType::SongPositionPointer,
		MidiType::SongSelect,
		MidiType::TuneRequest,
		MidiType::Clock,
		MidiType::Start,
		MidiType::Continue,
		MidiType::Stop,
		MidiType::ActiveSensing,
		MidiType::Reset
	};
	static_assert(sizeof(TYPES) / sizeof(TYPES[0]) == MHX_MIDI_TYPE_COUNT);
	return TYPES[mhx_midi_classify(&event)];
}

// Pack the status once and use the same clamping as subsequent field edits.
// Keep the C builders' strict argument validation independent of the C++ API.
template <class Event> static Event voice(Port port, unsigned status, int channel)
{
	const unsigned ch = static_cast<unsigned>(mhx::clamp(channel, 0, 15));
	return __builtin_bit_cast(Event, make_event(port, CHANNEL, status | ch, 0, 0));
}

NoteOnEvent::NoteOnEvent(Port port, int channel, int note, int velocity)
{
	*this = voice<NoteOnEvent>(port, 0x90, channel);
	set_note(note);
	set_velocity(velocity);
}

NoteOffEvent::NoteOffEvent(Port port, int channel, int note, int velocity)
{
	*this = voice<NoteOffEvent>(port, 0x80, channel);
	set_note(note);
	set_velocity(velocity);
}

NoteOffEvent NoteOffEvent::zero_velocity_note_on(Port port, int channel, int note)
{
	auto event = voice<NoteOffEvent>(port, 0x90, channel);
	event.set_note(note);
	return event;
}

PolyAftertouchEvent::PolyAftertouchEvent(Port port, int channel, int note, int pressure)
{
	*this = voice<PolyAftertouchEvent>(port, 0xa0, channel);
	set_note(note);
	set_pressure(pressure);
}

ControlChangeEvent::ControlChangeEvent(Port port, int channel, int controller, int value)
{
	*this = voice<ControlChangeEvent>(port, 0xb0, channel);
	set_controller(controller);
	set_value(value);
}

ProgramChangeEvent::ProgramChangeEvent(Port port, int channel, int program)
{
	*this = voice<ProgramChangeEvent>(port, 0xc0, channel);
	set_program(program);
}

ChannelPressureEvent::ChannelPressureEvent(Port port, int channel, int pressure)
{
	*this = voice<ChannelPressureEvent>(port, 0xd0, channel);
	set_pressure(pressure);
}

PitchBendEvent::PitchBendEvent(Port port, int channel, int value)
{
	*this = voice<PitchBendEvent>(port, 0xe0, channel);
	set_value(value);
}

SysExEvent::SysExEvent(Port port, const uint8_t *bytes, size_t count)
{
	*this = __builtin_bit_cast(SysExEvent, mhx_midi_sysex(port, bytes, count));
}

TimeCodeEvent::TimeCodeEvent(Port port, int quarter_frame)
{
	*this = __builtin_bit_cast(TimeCodeEvent, make_event(port, COMMON_2, 0xf1, 0, 0));
	set_quarter_frame(quarter_frame);
}

SongPositionPointerEvent::SongPositionPointerEvent(Port port, int position)
{
	*this = __builtin_bit_cast(SongPositionPointerEvent, make_event(port, COMMON_3, 0xf2, 0, 0));
	set_position(position);
}

SongSelectEvent::SongSelectEvent(Port port, int song)
{
	*this = __builtin_bit_cast(SongSelectEvent, make_event(port, COMMON_2, 0xf3, 0, 0));
	set_song(song);
}

TuneRequestEvent::TuneRequestEvent(Port port)
{
	*this = __builtin_bit_cast(TuneRequestEvent, mhx_midi_tune_request(port));
}

ClockEvent::ClockEvent(Port port)
{
	*this = __builtin_bit_cast(ClockEvent, mhx_midi_clock(port));
}

StartEvent::StartEvent(Port port)
{
	*this = __builtin_bit_cast(StartEvent, mhx_midi_start(port));
}

ContinueEvent::ContinueEvent(Port port)
{
	*this = __builtin_bit_cast(ContinueEvent, mhx_midi_continue(port));
}

StopEvent::StopEvent(Port port)
{
	*this = __builtin_bit_cast(StopEvent, mhx_midi_stop(port));
}

ActiveSensingEvent::ActiveSensingEvent(Port port)
{
	*this = __builtin_bit_cast(ActiveSensingEvent, mhx_midi_active_sensing(port));
}

ResetEvent::ResetEvent(Port port)
{
	*this = __builtin_bit_cast(ResetEvent, mhx_midi_reset(port));
}

} // namespace mhx
