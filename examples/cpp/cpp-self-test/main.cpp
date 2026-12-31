/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx.hpp>
#include <mhx/fixed_vector.hpp>
#include <mhx/note_tracker.hpp>
#include <mhx/queue.hpp>
#include <mhx/ring_buffer.hpp>

// These tests run in memory. No cables, MIDI sources or receivers are needed.
#define CHECK(expression)    \
	do                       \
	{                        \
		if (!(expression))   \
			return __LINE__; \
	} while (0)

using mhx::MidiEvent;
using mhx::WriteResult;

struct Listener
{
	unsigned m_presses = 0, m_releases = 0, m_keys = 0, m_realtime = 0, m_other = 0;

	void on_midi(mhx::NoteOnEvent)
	{
		++m_presses;
	}

	void on_midi(mhx::NoteEvent)
	{
		++m_releases;
	}

	void on_midi(mhx::KeyEvent)
	{
		++m_keys;
	}

	void on_midi(mhx::RealtimeEvent)
	{
		++m_realtime;
	}

	void on_midi(MidiEvent)
	{
		++m_other;
	}
};

static unsigned check_notes()
{
	static_assert(sizeof(MidiEvent) == 4 && sizeof(mhx::NoteOnEvent) == 4);
	const mhx::NoteOnEvent  key(mhx::UsbA, mhx::Channel1, mhx::MiddleC, 100);
	const auto              zero = mhx::NoteOffEvent::zero_velocity_note_on(mhx::UsbA, 0, 60);
	const mhx::NoteOffEvent off(mhx::UsbA, 0, mhx::C4, 17);
	CHECK(key.valid() && key.channel() == 0 && key.note() == 60);
	CHECK(zero.type() == mhx::MidiType::NoteOff && zero.byte(0) == 0x90);
	CHECK(off.byte(0) == 0x80 && off.velocity() == 17);
	mhx::NoteOnEvent limited(mhx::UsbA, 16, -12, 0);
	CHECK(limited.channel() == 15 && limited.note() == 0 && limited.velocity() == 1);
	limited.set_channel(-1);
	limited.set_note(300);
	limited.set_velocity(128);
	CHECK(limited.channel() == 0 && limited.note() == 127 && limited.velocity() == 127);
	CHECK(!mhx::NoteOnEvent(mhx::InvalidPort, 0, 60, 1).valid());

	Listener        listener;
	const MidiEvent messages[] = {
		key,
		zero,
		off,
		mhx::PolyAftertouchEvent(mhx::UsbA, 0, mhx::C4, 90),
		mhx::ClockEvent(mhx::UsbA),
		mhx::ProgramChangeEvent(mhx::UsbA, 0, 2)
	};
	for (auto event : messages)
		mhx::dispatch(event, listener);
	CHECK(listener.m_presses == 1 && listener.m_releases == 2 && listener.m_keys == 1);
	CHECK(listener.m_realtime == 1 && listener.m_other == 1);

	mhx::NoteEvent notes[2];
	CHECK(!notes[0].valid() && !notes[1].valid());
	CHECK(messages[0].try_as(notes[0]) && notes[0].note() == mhx::C4);
	CHECK(messages[1].try_as(notes[1]) && notes[1].is<mhx::NoteOffEvent>());
	CHECK(!messages[3].try_as(notes[1]) && notes[1].byte(0) == 0x90);

	mhx::NoteTracker<2> held;
	auto                shifted = key;
	shifted.set_note(mhx::C5);
	CHECK(shifted.set_port(mhx::SerialB));
	CHECK(held.press(key, shifted) && held.press(key, key));
	CHECK(held.full() && !held.press(key, key));
	CHECK(!held.find(mhx::NoteOffEvent(mhx::UsbB, 0, 60)));
	CHECK(!held.find(mhx::NoteOffEvent(mhx::UsbA, 1, 60)));
	const auto *match = held.find(zero);
	CHECK(match && match->note() == 72 && match->port() == mhx::SerialB);
	CHECK(held.release(zero));
	match = held.find(off);
	CHECK(match && match->note() == 60 && match->port() == mhx::UsbA);
	CHECK(held.release(off) && !held.release(off) && !held.size());
	return 0;
}

// Both the in-memory FIFO and the app output have three slots in this test.
static unsigned check_writer(mhx::MidiWriter auto &writer)
{
	const MidiEvent pair[] = {
		mhx::NoteOnEvent(mhx::SerialA, 5, 60, 90),
		mhx::NoteOffEvent(mhx::SerialA, 5, 60)
	};
	const MidiEvent invalid[] = {pair[0], MidiEvent{}};
	CHECK(writer.try_write(invalid, 2) == WriteResult::Invalid);
	CHECK(writer.try_write(pair, 2) == WriteResult::Accepted);
	CHECK(writer.try_write(pair, 2) == WriteResult::WouldBlock);
	// A rejected batch must leave the third slot available.
	CHECK(writer.try_write(mhx::ClockEvent(mhx::SerialB)) == WriteResult::Accepted);
	CHECK(writer.try_write(pair[0]) == WriteResult::WouldBlock);
	return 0;
}

// Feed synthetic edges and use the real wait API to wake for a hold without a release.
static unsigned check_buttons()
{
	using namespace mhx::literals;

	mhx::ButtonGestures gestures({.m_long_press_us = 2000, .m_click_gap_us = 1000});
	CHECK(!gestures.process({0, true, false}).m_long_press);
	CHECK(gestures.process({500, false, false}).m_short_press);
	CHECK(!gestures.process({1000, true, false}).m_clicks);
	CHECK(gestures.process({1600, false, false}).m_short_press);
	CHECK(gestures.advance(2600).m_clicks == 2);

	const auto start = mhx::time::now();
	CHECK(!gestures.process({start.us(), true, false}).m_long_press);
	CHECK(gestures.pending());
	const auto deadline = start + 2_ms;
	CHECK(deadline.us() == gestures.deadline_us());
	mhx::MidiWait wait;
	CHECK(wait.wait_until(deadline) == mhx::WaitResult::Ready);
	const auto now = mhx::time::loop();
	CHECK(deadline.reached(now) && now - start >= 2_ms);
	CHECK(gestures.advance(now.us()).m_long_press && !gestures.pending());
	CHECK(!gestures.process({mhx::time::now_us(), false, false}).m_short_press);
	return 0;
}

static unsigned check_containers()
{
	mhx::Queue<unsigned, 2>       pending;
	mhx::RingBuffer<unsigned, 2>  history;
	mhx::FixedVector<unsigned, 3> held;
	for (unsigned note = 60; note <= 62; ++note)
	{
		CHECK(pending.try_push(note) == (note < 62));
		history.push(note);
		CHECK(held.try_push_back(note));
	}
	CHECK(pending.front() && *pending.front() == 60 && pending.pop());
	CHECK(pending.try_push(62) && *pending.front() == 61 && *pending.back() == 62);
	CHECK(history.size() == 2 && history[0] == 61 && history[1] == 62);
	CHECK(held.erase(1) && held.size() == 2 && held[0] == 60 && held[1] == 62);
	return 0;
}

static unsigned check_fifo()
{
	mhx::MidiQueue<3>      queue;
	mhx::MidiWriterAdapter adapter(queue);
	mhx::IMidiWriter      &writer = adapter;
	if (unsigned line = check_writer(writer))
		return line;
	CHECK(queue.size() == 3 && queue.front() && queue.front()->type() == mhx::MidiType::NoteOn);
	CHECK(queue.pop());
	CHECK(writer.try_write(mhx::StartEvent(mhx::UsbA)) == WriteResult::Accepted);
	CHECK(queue.front() && queue.front()->type() == mhx::MidiType::NoteOff && queue.pop());
	CHECK(queue.front() && queue.front()->type() == mhx::MidiType::Clock && queue.pop());
	CHECK(queue.front() && queue.front()->type() == mhx::MidiType::Start && queue.pop());
	CHECK(!queue.front() && !queue.pop());
	return 0;
}

struct SelfTest : mhx::BasicMidiApp<3>
{
	static inline unsigned s_failure = 0;

	unsigned check()
	{
		if (mhx::usb_inputs())
			CHECK(mhx::set_all_usb_inputs_backpressure_us(5000));
		if (unsigned line = check_notes())
			return line;
		if (unsigned line = check_buttons())
			return line;
		if (unsigned line = check_containers())
			return line;
		if (unsigned line = check_fifo())
			return line;
		CHECK(m_output.wait_for_space(4) == WriteResult::Invalid);
		CHECK(m_output.try_send(mhx::ClockEvent(mhx::VirtualA)) == WriteResult::Invalid);
		// Unknown boards may expose USB only. The in-memory FIFO always tests both jacks.
		return mhx::serial_outputs() >= 2 ? check_writer(m_output) : 0;
	}

	void on_start()
	{
		s_failure = check();
		// Drop every test event before the first iteration, even if a check failed.
		m_output.discard();
		if (s_failure)
			mhx::log::error("cpp-self-test FAIL line %u", s_failure);
		else
			mhx::log::info("cpp-self-test PASS");
	}
};

int main()
{
	return mhx::run<SelfTest>() || SelfTest::s_failure;
}
