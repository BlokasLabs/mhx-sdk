/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_CODEC_H
#define MHX_MIDI_CODEC_H

/// @file
/// Decode MIDI bytes and USB packets, or encode a normalized event for USB.

#include <mhx/midi_event.h>
#include <mhx-runtime/midi_types.h>

#ifdef __cplusplus
extern "C" {
#endif

/// First and last observed bytes of one message or SysEx fragment, in the `mhx_time_now_us()`
/// clock domain. Running status starts at the first data byte. Real-time messages can finish
/// before an earlier partial message. Zero is valid. Subtract as `uint32_t` for durations shorter
/// than one wrap.
typedef struct
{
	uint32_t first_us, last_us;
} mhx_midi_timing_t;

/// Per-source stream state shared by serial and USB decoders.
typedef struct
{
	uint8_t  status, used, data[3];
	bool     timed;
	uint32_t first_us;
} mhx_midi_stream_decoder_t;

/// Initialize decoder and reader state to zero before first use.
typedef mhx_midi_stream_decoder_t mhx_serial_midi_port_decoder_t;

/// Independent decode state for each serial input. Initialize to zero.
typedef struct
{
	mhx_serial_midi_port_decoder_t ports[MHX_SERIAL_MIDI_PORT_COUNT];
} mhx_serial_midi_decoder_t;

/// Decode one tagged byte. A gap resets only the affected input.
///
/// @param timestamp_us Supply a timestamp for every byte when tracking timing.
/// @param[out] timing Optional timing result, written only on completion.
/// @return `1` for an event, `0` for an incomplete or ignored message, or `-1` for invalid
/// arguments.
int mhx_serial_midi_decode(
	mhx_serial_midi_decoder_t     *decoder,
	const mhx_serial_midi_input_t *item,
	mhx_midi_event_t              *event,
	const uint32_t                *timestamp_us,
	mhx_midi_timing_t             *timing
);

/// Encode an event addressed to USB A–P. The driver checks the active profile at send time.
///
/// @param[out] packet Encoded USB MIDI packet.
/// @return `0` on success or `-1` for invalid input.
int mhx_usb_midi_encode(const mhx_midi_event_t *event, mhx_usb_midi_packet_t *packet);

/// Per-cable decode state and current stream generation. Initialize to zero.
typedef struct
{
	mhx_midi_stream_decoder_t cables[MHX_USB_MIDI_MAX_PORTS];
	uint32_t                  generation;
} mhx_usb_midi_decoder_t;

/// Decode one packet. Zero-initialize the decoder before use. A generation change resets partial
/// messages on every cable.
///
/// @param timestamp_us Supply a timestamp for every packet when tracking timing.
/// @param[out] events Space for up to three completed events.
/// @param[out] timing Optional array of three timing slots corresponding to the events.
/// @return Number of completed events (0–3), or `-1` for invalid arguments.
int mhx_usb_midi_decode(
	mhx_usb_midi_decoder_t      *decoder,
	uint32_t                     generation,
	const mhx_usb_midi_packet_t *packet,
	mhx_midi_event_t             events[3],
	const uint32_t              *timestamp_us,
	mhx_midi_timing_t            timing[3]
);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // MHX_MIDI_CODEC_H
