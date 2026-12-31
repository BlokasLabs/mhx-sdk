/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_EVENT_HPP
#define MHX_MIDI_EVENT_HPP

/// @file
/// Four-byte MIDI messages, SysEx fragments and checked event conversions.

#include <mhx/algorithm.hpp>
#include <stddef.h>
#include <stdint.h>

namespace mhx
{

/// Logical input or output. Virtual ports 4 through 15 are available for app routing.
enum Port : uint8_t
{
	SerialA,
	SerialB,
	SerialC,
	SerialD,
	VirtualA,
	VirtualB,
	VirtualC,
	VirtualD,
	VirtualE,
	VirtualF,
	VirtualG,
	VirtualH,
	VirtualI,
	VirtualJ,
	VirtualK,
	VirtualL,
	UsbA,
	UsbB,
	UsbC,
	UsbD,
	UsbE,
	UsbF,
	UsbG,
	UsbH,
	UsbI,
	UsbJ,
	UsbK,
	UsbL,
	UsbM,
	UsbN,
	UsbO,
	UsbP,
	InvalidPort = 255
};

/// Named channels are zero-based, just like integer arguments.
enum Channel : uint8_t
{
	Channel1 = 0,
	Channel2,
	Channel3,
	Channel4,
	Channel5,
	Channel6,
	Channel7,
	Channel8,
	Channel9,
	Channel10,
	Channel11,
	Channel12,
	Channel13,
	Channel14,
	Channel15,
	Channel16
};

/// MIDI note numbers. Middle C is C4 (60), Cs4 is C sharp, and Cm1 denotes C in octave -1.
// clang-format off
enum Note : uint8_t
{
	Cm1, Csm1, Dm1, Dsm1, Em1, Fm1, Fsm1, Gm1, Gsm1, Am1, Asm1, Bm1,
	C0, Cs0, D0, Ds0, E0, F0, Fs0, G0, Gs0, A0, As0, B0,
	C1, Cs1, D1, Ds1, E1, F1, Fs1, G1, Gs1, A1, As1, B1,
	C2, Cs2, D2, Ds2, E2, F2, Fs2, G2, Gs2, A2, As2, B2,
	C3, Cs3, D3, Ds3, E3, F3, Fs3, G3, Gs3, A3, As3, B3,
	C4, Cs4, D4, Ds4, E4, F4, Fs4, G4, Gs4, A4, As4, B4,
	C5, Cs5, D5, Ds5, E5, F5, Fs5, G5, Gs5, A5, As5, B5,
	C6, Cs6, D6, Ds6, E6, F6, Fs6, G6, Gs6, A6, As6, B6,
	C7, Cs7, D7, Ds7, E7, F7, Fs7, G7, Gs7, A7, As7, B7,
	C8, Cs8, D8, Ds8, E8, F8, Fs8, G8, Gs8, A8, As8, B8,
	C9, Cs9, D9, Ds9, E9, F9, Fs9, G9,
	MiddleC = C4
};
// clang-format on

/// Classification of a normalized message. Note On with velocity zero classifies as Note Off.
enum class MidiType : uint8_t
{
	Unknown,
	NoteOn,
	NoteOff,
	PolyAftertouch,
	ControlChange,
	ProgramChange,
	ChannelPressure,
	PitchBend,
	SysEx,
	TimeCode,
	SongPositionPointer,
	SongSelect,
	TuneRequest,
	Clock,
	Start,
	Continue,
	Stop,
	ActiveSensing,
	Reset
};

/// One normalized message or SysEx fragment. Default construction gives an invalid
/// event for use in containers. Constructors and setters clamp numeric fields
/// to their MIDI ranges. Invalid ports and malformed SysEx give invalid events.
class MidiEvent
{
public:
	/// Get the logical input, or the destination after routing.
	constexpr Port port() const
	{
		return static_cast<Port>(m_header >> 3);
	}

	/// Set the destination. An invalid port invalidates the event.
	constexpr bool set_port(Port port)
	{
		if (port > UsbP)
		{
			*this = {};
			return false;
		}
		m_header = static_cast<uint8_t>((port << 3) | (m_header & 7));
		return true;
	}

	/// Number of MIDI bytes, or zero for an invalid message.
	uint8_t length() const;

	/// Test the message shape and data bytes. Port availability depends on the device.
	bool valid() const
	{
		return length() != 0;
	}

	/// Identify a message without changing its bytes.
	MidiType type() const;

	/// Get a MIDI byte by index. Only indices below length() carry message data.
	constexpr uint8_t byte(unsigned index) const
	{
		return index < 3 ? m_data[index] : 0;
	}

	/// Check for a concrete message or a family such as ChannelEvent.
	/// Invalid events never match.
	template <class T> bool is() const;

	/// Copy into a matching event type. Leave out unchanged on failure.
	template <class T> [[nodiscard]] bool try_as(T &out) const
	{
		if (!is<T>())
			return false;
		static_cast<MidiEvent &>(out) = *this;
		return true;
	}

protected:
	/// Clamp a data byte to its MIDI range. The status byte stays untouched.
	template <unsigned Index, int Minimum = 0> constexpr void set_data7(int value)
	{
		static_assert(Index == 1 || Index == 2);
		m_data[Index] = static_cast<uint8_t>(mhx::clamp(value, Minimum, 127));
	}

	/// Store a saturated 14-bit value, least significant byte first.
	constexpr void set_data14(int value)
	{
		const int limited = mhx::clamp(value, 0, 16383);
		m_data[1] = static_cast<uint8_t>(limited & 127);
		m_data[2] = static_cast<uint8_t>(limited >> 7);
	}

private:
	friend struct ChannelEvent;
	friend struct NoteEvent;

	uint8_t m_header = 0;
	uint8_t m_data[3] = {};
};

static_assert(sizeof(MidiEvent) == 4);

/// A message addressed to a MIDI channel.
struct ChannelEvent : MidiEvent
{
	ChannelEvent() = default;

	/// Zero-based channel, from 0 through 15.
	constexpr uint8_t channel() const
	{
		return byte(0) & 15;
	}

	/// Clamp the channel to 0 through 15 without altering the message type.
	constexpr void set_channel(int channel)
	{
		m_data[0] = static_cast<uint8_t>((m_data[0] & 0xf0) | mhx::clamp(channel, 0, 15));
	}
};

/// A note press, release or polyphonic pressure message for a single key.
struct KeyEvent : ChannelEvent
{
	KeyEvent() = default;

	/// MIDI note number from 0 through 127.
	constexpr uint8_t note() const
	{
		return byte(1);
	}

	/// Clamp the note number to 0 through 127 without changing velocity or pressure.
	constexpr void set_note(int note)
	{
		set_data7<1>(note);
	}
};

/// A note press or release, including a Note On with zero velocity.
struct NoteEvent : KeyEvent
{
	NoteEvent() = default;

	/// Attack or release velocity.
	constexpr uint8_t velocity() const
	{
		return byte(2);
	}

	/// Clamp attacks to 1 through 127 and releases to 0 through 127.
	constexpr void set_velocity(int velocity)
	{
		if ((m_data[0] & 0xf0) == 0x90 && m_data[2])
			set_data7<2, 1>(velocity);
		else
			set_release_velocity(velocity);
	}

protected:
	/// Adding velocity to a zero-velocity Note On must keep it a release.
	constexpr void set_release_velocity(int velocity)
	{
		if (velocity > 0)
			m_data[0] &= 0xef; // Both release encodings become 0x8n.
		set_data7<2>(velocity);
	}
};

/// Any system message, including SysEx fragments and real-time bytes.
struct SystemEvent : MidiEvent
{
	SystemEvent() = default;
};

/// Time Code Quarter Frame, Song Position Pointer, Song Select or Tune Request.
struct SystemCommonEvent : SystemEvent
{
	SystemCommonEvent() = default;
};

/// A single real-time byte in the range 0xF8 through 0xFF, including reserved values.
struct RealtimeEvent : SystemEvent
{
	RealtimeEvent() = default;
};

namespace detail
{

template <MidiType Type, class Base> struct TypedEvent : Base
{
	static constexpr MidiType KIND = Type;
};

} // namespace detail

/// A key press with velocity from 1 through 127.
struct NoteOnEvent : detail::TypedEvent<MidiType::NoteOn, NoteEvent>
{
	NoteOnEvent() = default;
	NoteOnEvent(Port port, int channel, int note, int velocity);

	/// Clamp attack velocity to 1 through 127 so the message remains a press.
	constexpr void set_velocity(int velocity)
	{
		set_data7<2, 1>(velocity);
	}
};

/// A key release in either wire encoding.
struct NoteOffEvent : detail::TypedEvent<MidiType::NoteOff, NoteEvent>
{
	NoteOffEvent() = default;
	NoteOffEvent(Port port, int channel, int note, int velocity = 0);

	/// Clamp release velocity to 0 through 127. Nonzero values use Note Off status.
	constexpr void set_velocity(int velocity)
	{
		set_release_velocity(velocity);
	}

	/// Encode a release as Note On with velocity zero instead of the usual Note Off.
	static NoteOffEvent zero_velocity_note_on(Port port, int channel, int note);
};

/// Pressure on an individual key.
struct PolyAftertouchEvent : detail::TypedEvent<MidiType::PolyAftertouch, KeyEvent>
{
	PolyAftertouchEvent() = default;
	PolyAftertouchEvent(Port port, int channel, int note, int pressure);

	/// Pressure on this key from 0 through 127.
	constexpr uint8_t pressure() const
	{
		return byte(2);
	}

	/// Clamp the pressure on this key to 0 through 127.
	constexpr void set_pressure(int pressure)
	{
		set_data7<2>(pressure);
	}
};

/// A controller number and its new value.
struct ControlChangeEvent : detail::TypedEvent<MidiType::ControlChange, ChannelEvent>
{
	ControlChangeEvent() = default;
	ControlChangeEvent(Port port, int channel, int controller, int value);

	/// Controller number from 0 through 127.
	constexpr uint8_t controller() const
	{
		return byte(1);
	}

	/// Clamp the controller number to 0 through 127.
	constexpr void set_controller(int controller)
	{
		set_data7<1>(controller);
	}

	/// Controller value from 0 through 127.
	constexpr uint8_t value() const
	{
		return byte(2);
	}

	/// Clamp the controller value to 0 through 127.
	constexpr void set_value(int value)
	{
		set_data7<2>(value);
	}
};

/// A program selection.
struct ProgramChangeEvent : detail::TypedEvent<MidiType::ProgramChange, ChannelEvent>
{
	ProgramChangeEvent() = default;
	ProgramChangeEvent(Port port, int channel, int program);

	/// Zero-based program number from 0 through 127.
	constexpr uint8_t program() const
	{
		return byte(1);
	}

	/// Clamp the zero-based program number to 0 through 127.
	constexpr void set_program(int program)
	{
		set_data7<1>(program);
	}
};

/// Channel-wide pressure.
struct ChannelPressureEvent : detail::TypedEvent<MidiType::ChannelPressure, ChannelEvent>
{
	ChannelPressureEvent() = default;
	ChannelPressureEvent(Port port, int channel, int pressure);

	/// Channel pressure from 0 through 127.
	constexpr uint8_t pressure() const
	{
		return byte(1);
	}

	/// Clamp the channel pressure to 0 through 127.
	constexpr void set_pressure(int pressure)
	{
		set_data7<1>(pressure);
	}
};

/// Pitch wheel position from 0 through 16383, centered at 8192.
struct PitchBendEvent : detail::TypedEvent<MidiType::PitchBend, ChannelEvent>
{
	PitchBendEvent() = default;
	PitchBendEvent(Port port, int channel, int value);

	/// Pitch wheel position from 0 through 16383.
	constexpr uint16_t value() const
	{
		return static_cast<uint16_t>(byte(1) | (byte(2) << 7));
	}

	/// Clamp the pitch wheel position to 0 through 16383.
	constexpr void set_value(int value)
	{
		set_data14(value);
	}
};

/// A SysEx fragment including any 0xF0 and 0xF7. Use three bytes unless ending in 0xF7.
struct SysExEvent : detail::TypedEvent<MidiType::SysEx, SystemEvent>
{
	SysExEvent() = default;
	SysExEvent(Port port, const uint8_t *bytes, size_t count);

	/// True on a fragment starting with 0xF0.
	constexpr bool starts_message() const
	{
		return byte(0) == 0xf0;
	}

	/// True on a fragment ending in 0xF7.
	bool ends_message() const
	{
		return byte(length() - 1u) == 0xf7;
	}
};

/// MIDI Time Code Quarter Frame.
struct TimeCodeEvent : detail::TypedEvent<MidiType::TimeCode, SystemCommonEvent>
{
	TimeCodeEvent() = default;
	TimeCodeEvent(Port port, int quarter_frame);

	/// Packed quarter-frame data byte from 0 through 127.
	constexpr uint8_t quarter_frame() const
	{
		return byte(1);
	}

	/// Clamp the packed quarter-frame data byte to 0 through 127.
	constexpr void set_quarter_frame(int quarter_frame)
	{
		set_data7<1>(quarter_frame);
	}
};

/// Song Position Pointer in units of six MIDI clocks.
struct SongPositionPointerEvent
    : detail::TypedEvent<MidiType::SongPositionPointer, SystemCommonEvent>
{
	SongPositionPointerEvent() = default;
	SongPositionPointerEvent(Port port, int position);

	/// Song position from 0 through 16383.
	constexpr uint16_t position() const
	{
		return static_cast<uint16_t>(byte(1) | (byte(2) << 7));
	}

	/// Clamp the song position to 0 through 16383.
	constexpr void set_position(int position)
	{
		set_data14(position);
	}
};

/// A song selection.
struct SongSelectEvent : detail::TypedEvent<MidiType::SongSelect, SystemCommonEvent>
{
	SongSelectEvent() = default;
	SongSelectEvent(Port port, int song);

	/// Song number from 0 through 127.
	constexpr uint8_t song() const
	{
		return byte(1);
	}

	/// Clamp the song number to 0 through 127.
	constexpr void set_song(int song)
	{
		set_data7<1>(song);
	}
};

/// Request tuning.
struct TuneRequestEvent : detail::TypedEvent<MidiType::TuneRequest, SystemCommonEvent>
{
	TuneRequestEvent() = default;
	explicit TuneRequestEvent(Port port);
};

/// A MIDI Timing Clock tick.
struct ClockEvent : detail::TypedEvent<MidiType::Clock, RealtimeEvent>
{
	ClockEvent() = default;
	explicit ClockEvent(Port port);
};

/// Start playback.
struct StartEvent : detail::TypedEvent<MidiType::Start, RealtimeEvent>
{
	StartEvent() = default;
	explicit StartEvent(Port port);
};

/// Resume playback.
struct ContinueEvent : detail::TypedEvent<MidiType::Continue, RealtimeEvent>
{
	ContinueEvent() = default;
	explicit ContinueEvent(Port port);
};

/// Stop playback.
struct StopEvent : detail::TypedEvent<MidiType::Stop, RealtimeEvent>
{
	StopEvent() = default;
	explicit StopEvent(Port port);
};

/// An Active Sensing byte.
struct ActiveSensingEvent : detail::TypedEvent<MidiType::ActiveSensing, RealtimeEvent>
{
	ActiveSensingEvent() = default;
	explicit ActiveSensingEvent(Port port);
};

/// A MIDI System Reset.
struct ResetEvent : detail::TypedEvent<MidiType::Reset, RealtimeEvent>
{
	ResetEvent() = default;
	explicit ResetEvent(Port port);
};

namespace detail
{

/// Match a concrete message or any family it belongs to.
template <class... Events> struct MidiEventTypes
{
	static_assert(((sizeof(Events) == 4 && __is_trivially_copyable(Events)) && ...));

	template <class T> static bool matches(MidiEvent event)
	{
		static_assert((__is_base_of(T, Events) || ...), "Expected an MHX MIDI event type");
		const auto type = event.type();
		if constexpr (__is_base_of(T, RealtimeEvent))
		{
			if (type == MidiType::Unknown)
				return event.byte(0) >= 0xf8 && event.valid();
		}
		return ((__is_base_of(T, Events) && type == Events::KIND) || ...);
	}
};

/// All concrete MIDI event types, one per known message kind.
using EventTypes = MidiEventTypes<
	NoteOnEvent,
	NoteOffEvent,
	PolyAftertouchEvent,
	ControlChangeEvent,
	ProgramChangeEvent,
	ChannelPressureEvent,
	PitchBendEvent,
	SysExEvent,
	TimeCodeEvent,
	SongPositionPointerEvent,
	SongSelectEvent,
	TuneRequestEvent,
	ClockEvent,
	StartEvent,
	ContinueEvent,
	StopEvent,
	ActiveSensingEvent,
	ResetEvent
>;

} // namespace detail

template <class T> bool MidiEvent::is() const
{
	return detail::EventTypes::matches<T>(*this);
}

} // namespace mhx

#endif // MHX_MIDI_EVENT_HPP
