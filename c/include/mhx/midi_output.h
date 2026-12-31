/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_OUTPUT_H
#define MHX_MIDI_OUTPUT_H

/// @file
/// Send complete MIDI messages or SysEx fragments now or at a scheduled time.

#include <mhx/midi_event.h>
#include <mhx-runtime/midi_types.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Queue one whole event on its destination serial MIDI port.
///
/// @return `1` on success, `-EAGAIN` for insufficient space, or `-1` for invalid input.
int mhx_serial_midi_send_event(const mhx_midi_event_t *event);

/// Dispatch to the event's serial or USB output. Handle virtual ports in the app first.
///
/// @return `1` on success, `-EAGAIN` on backpressure, or `-1` for an invalid event or unavailable
/// destination.
int mhx_midi_send_event(const mhx_midi_event_t *event);

/// Schedule an event on its serial or USB output.
///
/// Serial transmission aims to start at the target. USB submission occurs no earlier than the
/// target. Past targets are eligible immediately. Keep the current time and all pending targets
/// within `INT32_MAX` microseconds of one another. Scheduled calls copy all input before
/// returning and never enqueue a prefix on error.
///
/// @param event Message or SysEx fragment with its destination set.
/// @param at_us Absolute target on the `mhx_time_now_us()` clock.
/// @param flags Zero, `MHX_MIDI_TX_PRIORITY` or `MHX_MIDI_TX_PROTECTED`.
/// @return `1` on success or a negative error, including `-EINVAL` for invalid requests,
/// `-ERANGE` beyond `MHX_MIDI_TX_MAX_AHEAD_US` and `-EAGAIN` on backpressure.
int mhx_midi_send_event_at(const mhx_midi_event_t *event, uint32_t at_us, unsigned flags);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // MHX_MIDI_OUTPUT_H
