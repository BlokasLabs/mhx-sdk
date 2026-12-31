/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_READER_H
#define MHX_MIDI_READER_H

/// @file
/// Read complete events from the serial and USB inputs with caller-owned buffers.

#include <mhx/midi_codec.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Buffered serial decoder. Initialize to zero and keep one reader per input stream.
typedef struct
{
	mhx_serial_midi_decoder_t decoder;
	mhx_serial_midi_input_t   items[MHX_MIDI_MAX_BATCH];
	uint32_t                  timestamps_us[MHX_MIDI_MAX_BATCH];
	uint8_t                   next, count;
	bool data_only; ///< Set before first read to skip timestamp prefetch and tracking.
} mhx_serial_midi_event_reader_t;

/// Read one event without blocking. Consume at most one batch per call. Use one reader and drain
/// prefetched input before waiting.
///
/// By default the reader retains timestamps even when `timing` is `NULL`. A `data_only` reader
/// requires `NULL` timing or returns `-ENOTSUP`. Drain prefetched items and reinitialize the
/// reader and decoder before changing modes.
///
/// @return `1` for an event, `0` if no event completed, or a negative error.
int mhx_serial_midi_read_event(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	mhx_midi_timing_t              *timing
);

/// Read without blocking and report gaps as soon as the first tagged byte is consumed.
///
/// @param[out] gap_ports Affected input bit (`1u << port`), or zero if there was no gap.
/// @return `1` for an event, `0` if none completed, or a negative error.
/// @see mhx_serial_midi_read_event()
int mhx_serial_midi_read_event_ex(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	uint32_t                       *gap_ports,
	mhx_midi_timing_t              *timing
);

/// Wait for an event or an input gap. Check `gap_ports` even on a zero result.
///
/// @param[out] gap_ports Bit mask of affected inputs, or zero if no gap occurred.
/// @return `1` for an event, `0` for a gap without a completed event, or a negative error.
int mhx_serial_midi_read_event_wait_ex(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	uint32_t                       *gap_ports,
	mhx_midi_timing_t              *timing
);

/// Check for prefetched bytes that the reader still needs to decode before sleeping.
static inline bool mhx_serial_midi_reader_pending(const mhx_serial_midi_event_reader_t *reader)
{
	return reader->next != reader->count;
}

/// Wait for a complete event. Use one reader for the stream to retain prefetched bytes.
///
/// @return `1` for an event or a negative error.
/// @see mhx_serial_midi_read_event()
int mhx_serial_midi_read_event_wait(
	mhx_serial_midi_event_reader_t *reader,
	mhx_midi_event_t               *event,
	mhx_midi_timing_t              *timing
);

/// Buffered USB decoder. Initialize to zero and drain pending events before waiting.
typedef struct
{
	mhx_usb_midi_decoder_t decoder;
	mhx_usb_midi_packet_t  packets[MHX_MIDI_MAX_BATCH];
	uint32_t               timestamps_us[MHX_MIDI_MAX_BATCH];
	mhx_midi_timing_t      timings[3];
	mhx_midi_event_t       events[3];
	uint32_t               generation;
	uint8_t                packet_next, packet_count, event_next, event_count;
	bool data_only; ///< Set before first read to skip timestamp prefetch and tracking.
} mhx_usb_midi_event_reader_t;

/// Read one event without blocking. Consume at most one batch per call. Use one reader and drain
/// prefetched input before waiting.
///
/// By default the reader retains timestamps even when `timing` is `NULL`. A `data_only` reader
/// requires `NULL` timing or returns `-ENOTSUP`. Drain prefetched items and reinitialize the
/// reader and decoder before changing modes.
///
/// @return `1` for an event, `0` if no event completed, or a negative error.
int mhx_usb_midi_read_event(
	mhx_usb_midi_event_reader_t *reader,
	mhx_midi_event_t            *event,
	mhx_midi_timing_t           *timing
);

/// Read without blocking and report input gaps. Check `gap_ports` even on a zero result.
///
/// @param[out] gap_ports Mask of affected logical inputs.
/// @return `1` for an event, `0` if none completed, or a negative error.
/// @see mhx_usb_midi_read_event()
int mhx_usb_midi_read_event_ex(
	mhx_usb_midi_event_reader_t *reader,
	mhx_midi_event_t            *event,
	uint32_t                    *gap_ports,
	mhx_midi_timing_t           *timing
);

/// Check for prefetched packets or decoded events to consume before waiting.
static inline bool mhx_usb_midi_reader_pending(const mhx_usb_midi_event_reader_t *reader)
{
	return reader->event_next != reader->event_count || reader->packet_next != reader->packet_count;
}

#ifdef __cplusplus
} // extern "C"
#endif

#endif // MHX_MIDI_READER_H
