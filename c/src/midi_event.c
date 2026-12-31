/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include "midi_internal.h"

_Static_assert(sizeof(mhx_midi_event_t) == 4, "MIDI event size");

uint8_t mhx_midi_length(const mhx_midi_event_t *event)
{
	if (!event)
		return 0;
	const uint8_t *d = event->data;
	unsigned       a = d[0], b = d[1], c = d[2];
	switch (event->header & 7)
	{
	case CHANNEL:
		if (a < 0x80 || a >= 0xf0 || b >= 0x80)
			return 0;
		if (a >= 0xc0 && a < 0xe0)
			return 2;
		return c < 0x80 ? 3 : 0;
	case SINGLE_BYTE:
		return a >= 0xf8 ? 1 : 0;
	case COMMON_2:
		return (a == 0xf1 || a == 0xf3) && b < 0x80 ? 2 : 0;
	case COMMON_3:
		return a == 0xf2 && (b | c) < 0x80 ? 3 : 0;
	case SYSEX_MORE:
		return (a == 0xf0 || a < 0x80) && (b | c) < 0x80 ? 3 : 0;
	case COMMON_OR_END:
		return a == 0xf6 || a == 0xf7 ? 1 : 0;
	case SYSEX_END_2:
		return (a == 0xf0 || a < 0x80) && b == 0xf7 ? 2 : 0;
	case SYSEX_END_3:
		return (a == 0xf0 || a < 0x80) && b < 0x80 && c == 0xf7 ? 3 : 0;
	}
	return 0;
}

mhx_midi_type_t mhx_midi_classify(const mhx_midi_event_t *event)
{
	if (!mhx_midi_valid(event))
		return MHX_MIDI_UNKNOWN;
	unsigned status = event->data[0];
	if (status < 0x80)
		return MHX_MIDI_SYSEX;
	if (status < 0xf0)
	{
		static const uint8_t VOICE[] = {
			MHX_MIDI_NOTE_OFF,
			MHX_MIDI_NOTE_ON,
			MHX_MIDI_POLY_AFTERTOUCH,
			MHX_MIDI_CONTROL_CHANGE,
			MHX_MIDI_PROGRAM_CHANGE,
			MHX_MIDI_CHANNEL_PRESSURE,
			MHX_MIDI_PITCH_BEND
		};
		if ((status >> 4) == 9 && !event->data[2])
			return MHX_MIDI_NOTE_OFF;
		return VOICE[(status >> 4) - 8];
	}
	static const uint8_t SYSTEM[] = {
		MHX_MIDI_SYSEX,
		MHX_MIDI_TIME_CODE,
		MHX_MIDI_SONG_POSITION_POINTER,
		MHX_MIDI_SONG_SELECT,
		MHX_MIDI_UNKNOWN,
		MHX_MIDI_UNKNOWN,
		MHX_MIDI_TUNE_REQUEST,
		MHX_MIDI_SYSEX,
		MHX_MIDI_CLOCK,
		MHX_MIDI_UNKNOWN,
		MHX_MIDI_START,
		MHX_MIDI_CONTINUE,
		MHX_MIDI_STOP,
		MHX_MIDI_UNKNOWN,
		MHX_MIDI_ACTIVE_SENSING,
		MHX_MIDI_RESET
	};
	return SYSTEM[status & 15];
}

bool mhx_midi_is_channel(const mhx_midi_event_t *event)
{
	return mhx_midi_valid(event) && (event->header & 7) == CHANNEL;
}

int mhx_midi_channel(const mhx_midi_event_t *event)
{
	return mhx_midi_is_channel(event) ? event->data[0] & 15 : -1;
}

bool mhx_midi_is_system_common(const mhx_midi_event_t *event)
{
	return mhx_midi_valid(event) && event->data[0] >= 0xf1 && event->data[0] <= 0xf6;
}

bool mhx_midi_is_realtime(const mhx_midi_event_t *event)
{
	return mhx_midi_valid(event) && event->data[0] >= 0xf8;
}

bool mhx_midi_is_sysex_start(const mhx_midi_event_t *event)
{
	return mhx_midi_valid(event) && event->data[0] == 0xf0;
}

bool mhx_midi_is_sysex_end(const mhx_midi_event_t *event)
{
	unsigned length = mhx_midi_length(event);
	return length && event->data[length - 1] == 0xf7;
}

static mhx_midi_event_t voice(
	unsigned port,
	unsigned status,
	unsigned channel,
	unsigned a,
	unsigned b
)
{
	if (channel > 15 || (a | b) > 127)
		return (mhx_midi_event_t){0};
	return make_event(port, CHANNEL, status | channel, a, b);
}

mhx_midi_event_t mhx_midi_note_on(unsigned port, unsigned channel, unsigned note, unsigned velocity)
{
	return voice(port, 0x90, channel, note, velocity);
}

mhx_midi_event_t mhx_midi_note_off(
	unsigned port,
	unsigned channel,
	unsigned note,
	unsigned velocity
)
{
	return voice(port, 0x80, channel, note, velocity);
}

mhx_midi_event_t mhx_midi_poly_aftertouch(
	unsigned port,
	unsigned channel,
	unsigned note,
	unsigned pressure
)
{
	return voice(port, 0xa0, channel, note, pressure);
}

mhx_midi_event_t mhx_midi_control_change(
	unsigned port,
	unsigned channel,
	unsigned controller,
	unsigned value
)
{
	return voice(port, 0xb0, channel, controller, value);
}

mhx_midi_event_t mhx_midi_program_change(unsigned port, unsigned channel, unsigned program)
{
	return voice(port, 0xc0, channel, program, 0);
}

mhx_midi_event_t mhx_midi_channel_pressure(unsigned port, unsigned channel, unsigned pressure)
{
	return voice(port, 0xd0, channel, pressure, 0);
}

mhx_midi_event_t mhx_midi_pitch_bend(unsigned port, unsigned channel, unsigned value)
{
	return voice(port, 0xe0, channel, value & 127, value >> 7);
}

mhx_midi_event_t mhx_midi_time_code(unsigned port, unsigned quarter_frame)
{
	if (quarter_frame > 127)
		return (mhx_midi_event_t){0};
	return make_event(port, COMMON_2, 0xf1, quarter_frame, 0);
}

mhx_midi_event_t mhx_midi_song_position_pointer(unsigned port, unsigned position)
{
	if (position > 16383)
		return (mhx_midi_event_t){0};
	return make_event(port, COMMON_3, 0xf2, position & 127, position >> 7);
}

mhx_midi_event_t mhx_midi_song_select(unsigned port, unsigned song)
{
	if (song > 127)
		return (mhx_midi_event_t){0};
	return make_event(port, COMMON_2, 0xf3, song, 0);
}

mhx_midi_event_t mhx_midi_tune_request(unsigned port)
{
	return make_event(port, COMMON_OR_END, 0xf6, 0, 0);
}

mhx_midi_event_t mhx_midi_clock(unsigned port)
{
	return make_event(port, SINGLE_BYTE, 0xf8, 0, 0);
}

mhx_midi_event_t mhx_midi_start(unsigned port)
{
	return make_event(port, SINGLE_BYTE, 0xfa, 0, 0);
}

mhx_midi_event_t mhx_midi_continue(unsigned port)
{
	return make_event(port, SINGLE_BYTE, 0xfb, 0, 0);
}

mhx_midi_event_t mhx_midi_stop(unsigned port)
{
	return make_event(port, SINGLE_BYTE, 0xfc, 0, 0);
}

mhx_midi_event_t mhx_midi_active_sensing(unsigned port)
{
	return make_event(port, SINGLE_BYTE, 0xfe, 0, 0);
}

mhx_midi_event_t mhx_midi_reset(unsigned port)
{
	return make_event(port, SINGLE_BYTE, 0xff, 0, 0);
}

mhx_midi_event_t mhx_midi_sysex(unsigned port, const uint8_t *bytes, size_t count)
{
	if (!bytes || !count || count > 3)
		return (mhx_midi_event_t){0};
	bool end = bytes[count - 1] == 0xf7;
	if (!end && count != 3)
		return (mhx_midi_event_t){0};
	mhx_midi_event_t event = make_event(
		port,
		SYSEX_MORE + (end ? count : 0),
		bytes[0],
		count >= 2 ? bytes[1] : 0,
		count == 3 ? bytes[2] : 0
	);
	return mhx_midi_valid(&event) ? event : (mhx_midi_event_t){0};
}
