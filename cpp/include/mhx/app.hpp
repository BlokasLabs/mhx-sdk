/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_APP_HPP
#define MHX_APP_HPP

#include <mhx/button.hpp>
#include <mhx/midi_dispatch.hpp>
#include <mhx/midi_output.hpp>
#include <mhx/time.hpp>

namespace mhx
{

/// Number of active MIDI inputs or outputs, from the app's perspective.
unsigned usb_inputs();
unsigned usb_outputs();
unsigned serial_inputs();
unsigned serial_outputs();

/// Set hold time in microseconds on the shared USB OUT endpoint. Zero drops overflow
/// immediately, UINT32_MAX holds indefinitely (the launch default).
bool set_all_usb_inputs_backpressure_us(uint32_t duration_us);

/// Read the live graceful stop flag, even within a long-running callback.
bool stop_requested();

/// Marks an optional callback signature in `App`. The deleted declaration lets
/// `run<T>()` detect a missing handler at compile time without a virtual call
/// or a default implementation. Omit this marker when defining a handler.
#define MHX_OPTIONAL_CALLBACK = delete

/// Define only the callbacks you need as public methods in your derived app.
/// Omit `override` and leave the base overloads hidden. Each MIDI event calls
/// the most specific matching `on_midi` overload you define.
/// To customize gestures, define `static constexpr mhx::ButtonTiming BUTTON_TIMING`.
class App
{
public:
	/// Called once before the first iteration of the app loop.
	void on_start() MHX_OPTIONAL_CALLBACK;

	/// Called on a debounced button press.
	void on_button_press() MHX_OPTIONAL_CALLBACK;
	/// Called on a debounced button release.
	void on_button_release() MHX_OPTIONAL_CALLBACK;
	/// Called immediately on each short release, even during a sequence of clicks.
	void on_button_short_press() MHX_OPTIONAL_CALLBACK;
	/// Called once when the hold threshold is reached, without waiting for release.
	void on_button_long_press() MHX_OPTIONAL_CALLBACK;
	/// Called once per group of short presses, including single clicks, after the gap.
	void on_button_clicks(unsigned count) MHX_OPTIONAL_CALLBACK;

	/// Report lost input before the next event, even if no complete event is ready.
	/// Each set bit in `ports` identifies an affected input by its port number.
	void on_midi_gap(uint32_t ports) MHX_OPTIONAL_CALLBACK;

	/// Catch any MIDI event without a more specific handler.
	void on_midi(MidiEvent event) MHX_OPTIONAL_CALLBACK;
	/// Any channel voice message, including control and program changes.
	void on_midi(ChannelEvent event) MHX_OPTIONAL_CALLBACK;
	/// A note press, release or polyphonic pressure message for a single key.
	void on_midi(KeyEvent event) MHX_OPTIONAL_CALLBACK;
	/// Handle both note presses and releases unless a more specific handler matches.
	void on_midi(NoteEvent event) MHX_OPTIONAL_CALLBACK;
	/// Note On with nonzero velocity.
	void on_midi(NoteOnEvent event) MHX_OPTIONAL_CALLBACK;
	/// Note Off or Note On with zero velocity. The original bytes are preserved.
	void on_midi(NoteOffEvent event) MHX_OPTIONAL_CALLBACK;
	/// Pressure on an individual key.
	void on_midi(PolyAftertouchEvent event) MHX_OPTIONAL_CALLBACK;
	/// Control Change with a controller number and value.
	void on_midi(ControlChangeEvent event) MHX_OPTIONAL_CALLBACK;
	/// Program Change on a channel.
	void on_midi(ProgramChangeEvent event) MHX_OPTIONAL_CALLBACK;
	/// Pressure across an entire channel.
	void on_midi(ChannelPressureEvent event) MHX_OPTIONAL_CALLBACK;
	/// Pitch Bend on a channel.
	void on_midi(PitchBendEvent event) MHX_OPTIONAL_CALLBACK;

	/// Any system message, including SysEx fragments and real-time bytes.
	void on_midi(SystemEvent event) MHX_OPTIONAL_CALLBACK;
	/// One System Exclusive fragment. Use `starts_message()` and `ends_message()` for boundaries.
	void on_midi(SysExEvent event) MHX_OPTIONAL_CALLBACK;
	/// Time Code Quarter Frame, Song Position Pointer, Song Select or Tune Request.
	void on_midi(SystemCommonEvent event) MHX_OPTIONAL_CALLBACK;
	/// MIDI Time Code Quarter Frame.
	void on_midi(TimeCodeEvent event) MHX_OPTIONAL_CALLBACK;
	/// Song Position Pointer.
	void on_midi(SongPositionPointerEvent event) MHX_OPTIONAL_CALLBACK;
	/// Song Select.
	void on_midi(SongSelectEvent event) MHX_OPTIONAL_CALLBACK;
	/// Tune Request.
	void on_midi(TuneRequestEvent event) MHX_OPTIONAL_CALLBACK;

	/// Any real-time byte, including reserved values 0xF9 and 0xFD.
	void on_midi(RealtimeEvent event) MHX_OPTIONAL_CALLBACK;
	/// MIDI Timing Clock tick.
	void on_midi(ClockEvent event) MHX_OPTIONAL_CALLBACK;
	/// MIDI Start message, independent of app startup.
	void on_midi(StartEvent event) MHX_OPTIONAL_CALLBACK;
	/// MIDI Continue message.
	void on_midi(ContinueEvent event) MHX_OPTIONAL_CALLBACK;
	/// MIDI Stop message, independent of app shutdown.
	void on_midi(StopEvent event) MHX_OPTIONAL_CALLBACK;
	/// Active Sensing byte.
	void on_midi(ActiveSensingEvent event) MHX_OPTIONAL_CALLBACK;
	/// MIDI System Reset message.
	void on_midi(ResetEvent event) MHX_OPTIONAL_CALLBACK;

	/// Called on graceful shutdown before the SDK tries to drain pending output.
	void on_stop() MHX_OPTIONAL_CALLBACK;
	/// For apps with `m_output`, this overload takes precedence over `on_stop()`.
	/// Call `out.discard()` to drop queued events before sending cleanup messages.
	void on_stop(MidiDispatcher &out) MHX_OPTIONAL_CALLBACK;
};

#undef MHX_OPTIONAL_CALLBACK

/// Give a MIDI application a fixed amount of shared output storage.
template <size_t Capacity> struct BasicMidiApp : App
{
	MidiOutputQueue<Capacity> m_output;
};

using MidiApp = BasicMidiApp<1024>;

/// Input sources have separate decoders. Each decoder retains any prefetched data.
enum class MidiInput
{
	Serial,
	Usb
};

/// Consume one event without blocking. Handle gap_ports first, even on a zero result.
/// Returns 1 for an event, 0 for no complete event, or a negative value on failure.
int read_midi(MidiInput input, MidiEvent &event, uint32_t &gap_ports);

enum class WaitResult
{
	Ready,
	Stopped,
	Error
};

/// Combine input and output interests in a custom loop. Construct a fresh wait per turn.
/// Stops always wake the wait. Disabled inputs are ignored.
class MidiWait
{
public:
	void readable(MidiInput input);
	void writable(const MidiDispatcher &output)
	{
		m_mask |= output.interests();
	}
	void buttons();
	[[nodiscard]] WaitResult wait();

	/// Wake for input, output, stop or an absolute deadline. Check timers against
	/// `time::loop()` on every ready iteration, including prefetched MIDI.
	[[nodiscard]] WaitResult wait_until(Timestamp deadline)
	{
		return wait_until(deadline.us());
	}

	/// Same wait with a raw microsecond timestamp.
	[[nodiscard]] WaitResult wait_until(uint32_t deadline_us);
	bool ready(MidiInput input) const;
	bool button_ready() const;

private:
	WaitResult finish(uint32_t ready);
	uint32_t m_mask = 0, m_buffered = 0, m_ready = 0;
};

namespace detail
{

template <class T>
constexpr bool HAS_OUTPUT = requires(T &app) { static_cast<MidiDispatcher &>(app.m_output); };

template <class T> bool interrupted(T &app)
{
	if constexpr (HAS_OUTPUT<T>)
		return app.m_output.interrupted();
	return false;
}

template <class T> int receive(T &app, MidiInput input)
{
	// Bound work per input so a flood cannot starve the other decoder or stop requests.
	for (unsigned i = 0; i < 8; ++i)
	{
		uint32_t  gaps;
		MidiEvent event;
		const int n = read_midi(input, event, gaps);
		if (n < 0)
			return -1;
		if constexpr (requires { app.on_midi_gap(gaps); })
		{
			if (gaps)
				app.on_midi_gap(gaps);
		}
		if (!n || interrupted(app))
			break;
		mhx::dispatch(event, app);
		if (interrupted(app))
			break;
	}
	return 0;
}

/// Enable gesture processing only for listeners with at least one gesture callback.
template <class T>
constexpr bool HAS_GESTURES = requires(T &app) { app.on_button_short_press(); } ||
                              requires(T &app) { app.on_button_long_press(); } ||
                              requires(T &app) { app.on_button_clicks(1u); };

/// Only apps that request grouped clicks need a timer after release.
template <class T> constexpr ButtonTiming button_timing()
{
	ButtonTiming timing;
	if constexpr (HAS_GESTURES<T> && requires { T::BUTTON_TIMING; })
		timing = T::BUTTON_TIMING;
	if constexpr (!requires(T &app) { app.on_button_clicks(1u); })
		timing.m_click_gap_us = 0;
	return timing;
}

/// Deliver a completed group before a hold that ended it.
template <class T> void deliver_gestures(T &app, ButtonGestures::Result result)
{
	if constexpr (requires { app.on_button_clicks(result.m_clicks); })
	{
		if (result.m_clicks)
			app.on_button_clicks(result.m_clicks);
	}
	if constexpr (requires { app.on_button_long_press(); })
	{
		if (result.m_long_press && !interrupted(app))
			app.on_button_long_press();
	}
}

/// Replay the captured edges before checking timeouts at the iteration boundary.
template <class T> int receive_buttons(T &app, const MidiWait &wait, ButtonGestures &gestures)
{
	if (wait.button_ready())
	{
		ButtonEdge edge;
		int        n;
		while ((n = read_button_edge(edge)) > 0)
		{
			ButtonGestures::Result result;
			if constexpr (HAS_GESTURES<T>)
			{
				result = gestures.process(edge);
				deliver_gestures(app, result);
				if (interrupted(app))
					return 0;
			}
			if (edge.m_resync)
				continue;
			if (edge.m_pressed)
			{
				if constexpr (requires { app.on_button_press(); })
					app.on_button_press();
			}
			else
			{
				if constexpr (requires { app.on_button_release(); })
					app.on_button_release();
				if constexpr (requires { app.on_button_short_press(); })
				{
					if (result.m_short_press && !interrupted(app))
						app.on_button_short_press();
				}
			}
			if (interrupted(app))
				return 0;
		}
		if (n < 0)
			return -1;
	}
	if constexpr (HAS_GESTURES<T>)
	{
		if (gestures.pending())
			deliver_gestures(app, gestures.advance(time::loop_us()));
	}
	return 0;
}

template <class T> int loop(T &app)
{
	// Consuming the edges also updates mhx::button_pressed() for MIDI-only handlers.
	constexpr bool BUTTONS = HAS_GESTURES<T> || requires { static_cast<App &>(app); } || requires {
		app.on_button_press();
	} || requires { app.on_button_release(); };
	constexpr bool INPUT = HANDLES_MIDI<T> || requires { app.on_midi_gap(uint32_t{}); };
	constexpr auto TIMING = button_timing<T>();
	static_assert(TIMING.m_long_press_us > 0 && TIMING.m_long_press_us <= INT32_MAX);
	static_assert(TIMING.m_click_gap_us <= INT32_MAX);
	ButtonGestures gestures(TIMING);
	while (!interrupted(app))
	{
		MidiWait wait;
		if constexpr (BUTTONS)
			wait.buttons();
		if constexpr (INPUT)
		{
			wait.readable(MidiInput::Serial);
			wait.readable(MidiInput::Usb);
		}
		if constexpr (HAS_OUTPUT<T>)
			wait.writable(app.m_output);

		const bool timed = HAS_GESTURES<T> && gestures.pending();
		switch (timed ? wait.wait_until(gestures.deadline_us()) : wait.wait())
		{
		case WaitResult::Error:
			return 1;
		case WaitResult::Stopped:
			return 0;
		case WaitResult::Ready:
			break;
		}
		if constexpr (HAS_OUTPUT<T>)
		{
			if (app.m_output.process() < 0)
				return 1;
		}
		if constexpr (BUTTONS)
		{
			if (receive_buttons(app, wait, gestures) < 0)
				return 1;
			if (interrupted(app))
				return 0;
		}
		if constexpr (INPUT)
		{
			constexpr MidiInput INPUTS[] = {MidiInput::Serial, MidiInput::Usb};
			for (auto port : INPUTS)
			{
				if (wait.ready(port) && receive(app, port) < 0)
					return 1;
				if (interrupted(app))
					return 0;
			}
		}
	}
	return 0;
}

} // namespace detail

/// Construct the app in static storage, then service its callbacks until graceful stop.
/// The most specific matching on_midi overload handles each event. No callbacks nest.
template <class T> int run()
{
	static T s_app;
	if constexpr (requires { s_app.on_start(); })
		s_app.on_start();
	if (detail::loop(s_app))
		return 1;

	if constexpr (detail::HAS_OUTPUT<T>)
		s_app.m_output.m_stopping = true;
	if constexpr (requires { s_app.on_stop(s_app.m_output); })
		s_app.on_stop(s_app.m_output);
	else if constexpr (requires { s_app.on_stop(); })
		s_app.on_stop();
	if constexpr (detail::HAS_OUTPUT<T>)
	{
		if (s_app.m_output.drain_on_stop() == WriteResult::Error)
			return 1;
	}
	return 0;
}

} // namespace mhx

#endif // MHX_APP_HPP
