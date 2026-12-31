/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_EVENT_H
#define MHX_MIDI_EVENT_H

/// @file
/// Build and inspect normalized MIDI messages and SysEx fragments.

#include <mhx-runtime/midi_ports.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// One normalized message or SysEx fragment. Use accessors for the header. The channel and all
/// other MIDI bytes remain in data.
typedef struct
{
	uint8_t header;
	uint8_t data[3];
} mhx_midi_event_t;

/// Message type returned by `mhx_midi_classify()`.
typedef enum
{
	MHX_MIDI_UNKNOWN,
	MHX_MIDI_NOTE_ON,
	MHX_MIDI_NOTE_OFF,
	MHX_MIDI_POLY_AFTERTOUCH,
	MHX_MIDI_CONTROL_CHANGE,
	MHX_MIDI_PROGRAM_CHANGE,
	MHX_MIDI_CHANNEL_PRESSURE,
	MHX_MIDI_PITCH_BEND,
	MHX_MIDI_SYSEX,
	MHX_MIDI_TIME_CODE,
	MHX_MIDI_SONG_POSITION_POINTER,
	MHX_MIDI_SONG_SELECT,
	MHX_MIDI_TUNE_REQUEST,
	MHX_MIDI_CLOCK,
	MHX_MIDI_START,
	MHX_MIDI_CONTINUE,
	MHX_MIDI_STOP,
	MHX_MIDI_ACTIVE_SENSING,
	MHX_MIDI_RESET,
	MHX_MIDI_TYPE_COUNT
} mhx_midi_type_t;

/// Extract the logical port ID from the event header.
static inline uint8_t mhx_midi_port(const mhx_midi_event_t *event)
{
	return event->header >> 3;
}

/// An out-of-range destination invalidates the event, never wraps to port A.
static inline bool mhx_midi_set_port(mhx_midi_event_t *event, unsigned port)
{
	if (!event)
		return false;
	if (port > MHX_USB_MIDI_PORT_P)
	{
		event->header = event->data[0] = 0;
		return false;
	}
	event->header = (uint8_t)((port << 3) | (event->header & 7));
	return true;
}

/// Return the number of MIDI bytes in the message or fragment, or `0` for an invalid event.
uint8_t mhx_midi_length(const mhx_midi_event_t *event);

/// Check whether the event contains a valid message or SysEx fragment.
static inline bool mhx_midi_valid(const mhx_midi_event_t *event)
{
	return mhx_midi_length(event) != 0;
}

/// Identify the message type. A Note On with zero velocity classifies as Note Off without
/// changing the bytes.
mhx_midi_type_t mhx_midi_classify(const mhx_midi_event_t *event);

/// Return the zero-based MIDI channel (`0` to `15`), or `-1` if unavailable.
int mhx_midi_channel(const mhx_midi_event_t *event);

/// Check for a channel voice message.
bool mhx_midi_is_channel(const mhx_midi_event_t *event);

/// Check for a System Common message.
bool mhx_midi_is_system_common(const mhx_midi_event_t *event);

/// Check for a System Real-Time message.
bool mhx_midi_is_realtime(const mhx_midi_event_t *event);

/// Check whether this fragment starts a SysEx message.
bool mhx_midi_is_sysex_start(const mhx_midi_event_t *event);

/// Check whether this fragment ends a SysEx message.
bool mhx_midi_is_sysex_end(const mhx_midi_event_t *event);

/// Build a Note On message. Use logical ports 0–31, channels 0–15 and seven-bit data.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_note_on(
	unsigned port,
	unsigned channel,
	unsigned note,
	unsigned velocity
);

/// Build a Note Off message. Use logical ports 0–31, channels 0–15 and seven-bit data.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_note_off(
	unsigned port,
	unsigned channel,
	unsigned note,
	unsigned velocity
);

/// Build a Poly Aftertouch message. Use logical ports 0–31, channels 0–15 and seven-bit data.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_poly_aftertouch(
	unsigned port,
	unsigned channel,
	unsigned note,
	unsigned pressure
);

/// Build a Control Change message. Use logical ports 0–31, channels 0–15 and seven-bit data.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_control_change(
	unsigned port,
	unsigned channel,
	unsigned controller,
	unsigned value
);

/// Build a Program Change message. Use logical ports 0–31, channels 0–15 and seven-bit data.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_program_change(unsigned port, unsigned channel, unsigned program);

/// Build a Channel Pressure message. Use logical ports 0–31, channels 0–15 and seven-bit data.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_channel_pressure(unsigned port, unsigned channel, unsigned pressure);

/// Build a Pitch Bend message. Use logical ports 0–31, channels 0–15 and values 0–16383 (center
/// 8192).
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_pitch_bend(unsigned port, unsigned channel, unsigned value);

/// Build a Time Code Quarter Frame message. Use logical ports 0–31 and seven-bit data.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_time_code(unsigned port, unsigned quarter_frame);

/// Build a Song Position Pointer message. Use logical ports 0–31 and positions 0–16383.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_song_position_pointer(unsigned port, unsigned position);

/// Build a Song Select message. Use logical ports 0–31 and seven-bit data.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_song_select(unsigned port, unsigned song);

/// Build a Tune Request message. Use logical ports 0–31.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_tune_request(unsigned port);

/// Build a Timing Clock message. Use logical ports 0–31.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_clock(unsigned port);

/// Build a Start message. Use logical ports 0–31.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_start(unsigned port);

/// Build a Continue message. Use logical ports 0–31.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_continue(unsigned port);

/// Build a Stop message. Use logical ports 0–31.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_stop(unsigned port);

/// Build an Active Sensing message. Use logical ports 0–31.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_active_sensing(unsigned port);

/// Build a System Reset message. Use logical ports 0–31.
///
/// @return The message or an invalid event on error.
mhx_midi_event_t mhx_midi_reset(unsigned port);

/// Build a SysEx fragment, including `0xF0` and `0xF7` when present. Non-final fragments contain
/// exactly three bytes. Final fragments contain one to three bytes ending in `0xF7`.
///
/// @return The fragment or an invalid event on error.
mhx_midi_event_t mhx_midi_sysex(unsigned port, const uint8_t *bytes, size_t count);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // MHX_MIDI_EVENT_H
