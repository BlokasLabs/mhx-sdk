/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/midi_codec.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/wait.h>
#include <string.h>

// Check each vector in memory. This example never sends MIDI.
#define CHECK(expression)    \
	do                       \
	{                        \
		if (!(expression))   \
			return __LINE__; \
	} while (0)

static unsigned check_events(void)
{
	mhx_midi_event_t event = mhx_midi_pitch_bend(MHX_SERIAL_MIDI_PORT_C, 15, 8192);
	CHECK(mhx_midi_length(&event) == 3 && mhx_midi_channel(&event) == 15);
	CHECK(mhx_midi_classify(&event) == MHX_MIDI_PITCH_BEND);
	CHECK(event.data[0] == 0xef && event.data[1] == 0 && event.data[2] == 64);
	event = mhx_midi_note_on(MHX_USB_MIDI_PORT_P, 0, 60, 0);
	CHECK(mhx_midi_classify(&event) == MHX_MIDI_NOTE_OFF && event.data[0] == 0x90);
	CHECK(!mhx_midi_set_port(&event, 32) && !mhx_midi_valid(&event));
	event = mhx_midi_control_change(0, 16, 1, 0);
	CHECK(!mhx_midi_valid(&event));
	event = mhx_midi_program_change(0, 0, 128);
	CHECK(!mhx_midi_valid(&event));
	event = mhx_midi_pitch_bend(0, 0, 16384);
	CHECK(!mhx_midi_valid(&event));
	return 0;
}

static unsigned check_serial(void)
{
	// The second Control Change omits its status. A Clock interrupts it.
	const uint8_t             bytes[] = {0xb2, 0x10, 1, 0x10, 0xf8, 2};
	mhx_serial_midi_decoder_t decoder = {0};
	mhx_serial_midi_input_t   item = {.source = MHX_SERIAL_MIDI_PORT_B};
	mhx_midi_event_t          event;
	mhx_midi_timing_t         timing;
	for (unsigned i = 0; i < sizeof(bytes); ++i)
	{
		uint32_t timestamp = i * 320;
		item.byte = bytes[i];
		int n = mhx_serial_midi_decode(&decoder, &item, &event, &timestamp, &timing);
		if (i == 2 || i == 5)
		{
			CHECK(n == 1 && mhx_midi_classify(&event) == MHX_MIDI_CONTROL_CHANGE);
			CHECK(mhx_midi_port(&event) == item.source && mhx_midi_channel(&event) == 2);
			CHECK(event.data[1] == 0x10 && event.data[2] == bytes[i]);
			CHECK(timing.first_us == (i == 2 ? 0u : 960u) && timing.last_us == timestamp);
		}
		else if (i == 4)
		{
			CHECK(n == 1 && mhx_midi_classify(&event) == MHX_MIDI_CLOCK);
			CHECK(timing.first_us == timestamp && timing.last_us == timestamp);
		}
		else
			CHECK(n == 0);
	}
	// A gap cancels the previous status. Two data bytes alone cannot finish an event.
	item.flags = MHX_SERIAL_MIDI_GAP_BEFORE;
	CHECK(mhx_serial_midi_decode(&decoder, &item, &event, NULL, NULL) == 0);
	item.flags = 0;
	CHECK(mhx_serial_midi_decode(&decoder, &item, &event, NULL, NULL) == 0);
	return 0;
}

static unsigned check_usb(void)
{
	const uint8_t         start[] = {0xf0, 0x7d, 1};
	const uint8_t         end[] = {2, 0xf7};
	mhx_midi_event_t      fragment = mhx_midi_sysex(MHX_USB_MIDI_PORT_B, start, sizeof(start));
	mhx_usb_midi_packet_t packet;
	CHECK(mhx_usb_midi_encode(&fragment, &packet) == 0 && packet.header == 0x14);
	CHECK(memcmp(packet.data, start, sizeof(start)) == 0);

	mhx_usb_midi_decoder_t decoder = {0};
	mhx_midi_event_t       events[3];
	mhx_midi_timing_t      timing[3];
	uint32_t               timestamp = 42;
	CHECK(mhx_usb_midi_decode(&decoder, 1, &packet, events, &timestamp, timing) == 1);
	CHECK(mhx_midi_is_sysex_start(events) && !mhx_midi_is_sysex_end(events));
	CHECK(mhx_midi_port(events) == MHX_USB_MIDI_PORT_B);
	CHECK(timing[0].first_us == 42 && timing[0].last_us == 42);

	fragment = mhx_midi_sysex(MHX_USB_MIDI_PORT_B, end, sizeof(end));
	CHECK(mhx_usb_midi_encode(&fragment, &packet) == 0 && packet.header == 0x16);
	CHECK(packet.data[2] == 0 && memcmp(packet.data, end, sizeof(end)) == 0);
	CHECK(mhx_usb_midi_decode(&decoder, 1, &packet, events, NULL, NULL) == 1);
	CHECK(!mhx_midi_is_sysex_start(events) && mhx_midi_is_sysex_end(events));
	CHECK(mhx_midi_length(events) == 2 && memcmp(events[0].data, end, sizeof(end)) == 0);
	return 0;
}

int main(void)
{
	unsigned line = check_events();
	if (!line)
		line = check_serial();
	if (!line)
		line = check_usb();
	if (MHX_APP_USB_MIDI_INPUTS && mhx_usb_midi_set_all_inputs_backpressure_us(MHX_MS(5)))
		line = __LINE__;
	if (line)
		mhx_log_error("midi-self-test FAIL line %u", line);
	else
		mhx_log_info("midi-self-test PASS");
	mhx_wait_forever(MHX_STOP_REQUESTED);
	return line ? 1 : 0;
}
