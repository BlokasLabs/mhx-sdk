/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_INTERNAL_H
#define MHX_MIDI_INTERNAL_H

#include <mhx/midi_event.h>

/// Payload shapes stored in the low three header bits. Channel messages encode their length in
/// the status nibble. A final SysEx fragment includes the terminating `0xF7`.
enum
{
	CHANNEL = 0,
	SINGLE_BYTE,
	COMMON_2,
	COMMON_3,
	SYSEX_MORE,
	COMMON_OR_END, ///< Tune Request or a one-byte SysEx end.
	SYSEX_END_2,
	SYSEX_END_3
};

/// Pack a logical port and payload shape into the event header. The caller supplies a three-bit
/// shape and validated MIDI bytes.
///
/// @return The packed event or an invalid zero event for an out-of-range port.
static inline mhx_midi_event_t make_event(
	unsigned port,
	unsigned shape,
	unsigned a,
	unsigned b,
	unsigned c
)
{
	const mhx_midi_event_t invalid = {0, {0, 0, 0}};
	const mhx_midi_event_t event = {
		(uint8_t)((port << 3) | shape),
		{(uint8_t)a, (uint8_t)b, (uint8_t)c}
	};
	return port > MHX_USB_MIDI_PORT_P ? invalid : event;
}

#endif // MHX_MIDI_INTERNAL_H
