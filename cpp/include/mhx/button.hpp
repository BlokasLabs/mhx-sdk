/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_BUTTON_HPP
#define MHX_BUTTON_HPP

/// @file
/// Debounced button input and gesture recognition on the microsecond clock.

#include <mhx/time.hpp>

namespace mhx
{

/// Debounced level at launch or after the last consumed edge. False if unavailable.
bool button_pressed();

/// A debounced transition, or a level update after the device lost edge history.
struct ButtonEdge
{
	uint32_t m_time_us; ///< Time the driver accepted the transition.
	bool     m_pressed; ///< Debounced level after the transition.
	bool     m_resync;  ///< Lost history. Cancel pending gestures and use this level.
};

/// Read a timestamped edge, including resynchronization records.
/// Returns 1 for a record, 0 at the iteration boundary or a negative error.
int read_button_edge(ButtonEdge &edge);

/// Read the next transition, skipping resynchronization records.
/// Returns 1 for a press or release, 0 at the iteration boundary or a negative error.
int read_button_edge(bool &pressed);

/// Gesture thresholds in microseconds, each at most INT32_MAX.
struct ButtonTiming
{
	uint32_t m_long_press_us = time::ms(500); ///< A press this long is a hold.
	uint32_t m_click_gap_us = time::ms(300);  ///< Release to next press. Zero disables grouping.
};

/// Recognize gestures from timestamped edges. `run<T>()` does this automatically
/// for apps with gesture callbacks. Custom loops can use this class directly.
class ButtonGestures
{
public:
	/// A hold can finish a preceding sequence of short presses at the same time.
	struct Result
	{
		unsigned m_clicks = 0;          ///< Completed group of short presses, or zero.
		bool     m_short_press = false; ///< A short press ended on this edge.
		bool     m_long_press = false;  ///< A hold just reached the threshold.
	};

	/// Use a positive hold threshold. Set the gap to zero for immediate gestures only.
	constexpr explicit ButtonGestures(ButtonTiming timing = {}) : m_timing(timing)
	{
	}

	/// True while timing a press or waiting for the next click.
	constexpr bool pending() const
	{
		return m_down || m_clicks;
	}

	/// Absolute wake time while `pending()` is true. Zero is valid across clock wrap.
	constexpr uint32_t deadline_us() const
	{
		return m_deadline_us;
	}

	/// Process every edge in order before advancing to the iteration timestamp.
	[[nodiscard]] constexpr Result process(ButtonEdge edge)
	{
		if (edge.m_resync)
		{
			m_down = false;
			m_clicks = 0;
			return {};
		}

		Result result = advance(edge.m_time_us);
		if (edge.m_pressed)
		{
			m_down = true;
			m_deadline_us = edge.m_time_us + m_timing.m_long_press_us;
		}
		else if (m_down)
		{
			m_down = false;
			result.m_short_press = true;
			if (m_timing.m_click_gap_us)
			{
				++m_clicks;
				m_deadline_us = edge.m_time_us + m_timing.m_click_gap_us;
			}
		}
		return result;
	}

	/// After consuming the edges, expire any remaining timer at `time::loop_us()`.
	[[nodiscard]] constexpr Result advance(uint32_t now_us)
	{
		if (!pending() || !time::reached(now_us, m_deadline_us))
			return {};
		const Result result{.m_clicks = m_clicks, .m_long_press = m_down};
		m_clicks = 0;
		m_down = false;
		return result;
	}

private:
	ButtonTiming m_timing;
	uint32_t     m_deadline_us = 0;
	unsigned     m_clicks = 0;
	bool         m_down = false;
};

} // namespace mhx

#endif // MHX_BUTTON_HPP
