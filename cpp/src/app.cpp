/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/app.hpp>
#include <mhx/midi_reader.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/wait.h>
#include "device.hpp"

namespace mhx
{

namespace
{

mhx_serial_midi_event_reader_t g_serial;
mhx_usb_midi_event_reader_t    g_usb;

uint32_t input_mask(MidiInput input)
{
	return input == MidiInput::Serial ? MHX_SERIAL_MIDI_READABLE : MHX_USB_READABLE;
}

} // namespace

unsigned usb_inputs()
{
	return detail::device().usb_midi_inputs;
}
unsigned usb_outputs()
{
	return detail::device().usb_midi_outputs;
}

unsigned serial_inputs()
{
	return detail::device().serial_midi_inputs;
}

unsigned serial_outputs()
{
	return detail::device().serial_midi_outputs;
}

bool set_all_usb_inputs_backpressure_us(uint32_t duration_us)
{
	return !usb_inputs() || mhx_usb_midi_set_all_inputs_backpressure_us(duration_us) == 0;
}

bool stop_requested()
{
	return mhx_stop_requested();
}

int read_midi(MidiInput input, MidiEvent &event, uint32_t &gap_ports)
{
	mhx_midi_event_t raw;
	g_serial.data_only = g_usb.data_only = true;
	const int n = input == MidiInput::Serial
	                  ? mhx_serial_midi_read_event_ex(&g_serial, &raw, &gap_ports, nullptr)
	                  : mhx_usb_midi_read_event_ex(&g_usb, &raw, &gap_ports, nullptr);
	if (n > 0)
		event = __builtin_bit_cast(MidiEvent, raw);
	return n;
}

void MidiWait::readable(MidiInput input)
{
	const bool is_serial = input == MidiInput::Serial;
	if (!(is_serial ? serial_inputs() : usb_inputs()))
		return;
	m_mask |= input_mask(input);
	if (is_serial ? mhx_serial_midi_reader_pending(&g_serial) : mhx_usb_midi_reader_pending(&g_usb))
		m_buffered |= input_mask(input);
}

void MidiWait::buttons()
{
	if (detail::device().capabilities & MHX_CAP_BUTTON)
		m_mask |= MHX_BUTTON_EDGES;
}

WaitResult MidiWait::finish(uint32_t ready)
{
	m_ready = ready;
	if (m_ready & MHX_WAIT_ERROR)
		return WaitResult::Error;
	return m_ready & MHX_STOP_REQUESTED ? WaitResult::Stopped : WaitResult::Ready;
}

WaitResult MidiWait::wait()
{
	const auto interests = m_mask | MHX_STOP_REQUESTED;
	return finish(m_buffered ? mhx_poll(interests) | m_buffered : mhx_wait_forever(interests));
}

WaitResult MidiWait::wait_until(uint32_t deadline_us)
{
	if (m_buffered)
		return wait();
	return finish(mhx_wait(m_mask | MHX_STOP_REQUESTED, deadline_us));
}

bool MidiWait::ready(MidiInput input) const
{
	return m_ready & input_mask(input);
}
bool MidiWait::button_ready() const
{
	return m_ready & MHX_BUTTON_EDGES;
}

} // namespace mhx
