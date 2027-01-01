/*
 * Original MHX SDK template
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 */

#include <mhx.hpp>

struct Route
{
	mhx::MidiInput            m_input;
	mhx::Port                 m_first_input, m_first_output;
	unsigned                  m_outputs;
	mhx::MidiOutputQueue<128> m_pending;

	void prepare(mhx::MidiWait &wait)
	{
		if (m_pending.space())
			wait.readable(m_input);
		wait.writable(m_pending);
	}

	bool process(const mhx::MidiWait &wait)
	{
		if (m_pending.process() < 0)
			return false;
		if (!wait.ready(m_input))
			return true;
		for (unsigned i = 0; i < 8 && m_pending.space(); ++i)
		{
			mhx::MidiEvent event;
			uint32_t       gaps;
			int            n = mhx::read_midi(m_input, event, gaps);
			if (gaps)
				mhx::log::warn("MIDI input gap on mask 0x%08lx", (unsigned long)gaps);
			if (n <= 0)
				return n == 0;

			unsigned index = event.port() - m_first_input;
			if (index >= m_outputs)
				continue;
			event.set_port(static_cast<mhx::Port>(m_first_output + index));

			if (m_pending.try_send(event) != mhx::WriteResult::Accepted)
				return false;
		}
		return true;
	}
};

int main()
{
	static Route
		s_to_serial{mhx::MidiInput::Usb, mhx::UsbA, mhx::SerialA, mhx::serial_outputs(), {}};
	static Route s_to_usb{mhx::MidiInput::Serial, mhx::SerialA, mhx::UsbA, mhx::usb_outputs(), {}};

	if (!mhx::usb_inputs() && !mhx::usb_outputs())
		mhx::log::warn("The MIDI interface needs at least one USB MIDI port.");
	else
		mhx::log::info("Bridging USB and serial MIDI ports with matching letters.");

	for (;;)
	{
		mhx::MidiWait wait;
		s_to_serial.prepare(wait);
		s_to_usb.prepare(wait);
		switch (wait.wait())
		{
		case mhx::WaitResult::Error:
			return 1;
		case mhx::WaitResult::Stopped:
			(void)s_to_serial.m_pending.drain_on_stop();
			(void)s_to_usb.m_pending.drain_on_stop();
			return 0;
		case mhx::WaitResult::Ready:
			if (!s_to_serial.process(wait) || !s_to_usb.process(wait))
				return 1;
			break;
		}
	}
}
