/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_TIME_HPP
#define MHX_TIME_HPP

/// @file
/// Monotonic timestamps, signed intervals and integer literals for the microsecond clock.

#include <mhx/algorithm.hpp>
#include <stdint.h>

namespace mhx::time
{

/// Live monotonic microsecond counter, wrapping at 32 bits.
uint32_t now_us();

/// Snapshot from the start of this iteration. Blocking MIDI sends preserve it.
uint32_t loop_us();

/// Compare times separated by at most INT32_MAX microseconds, including across wrap.
constexpr bool reached(uint32_t now, uint32_t deadline)
{
	return now - deadline <= INT32_MAX;
}

/// Convert milliseconds to microseconds. The result must fit in uint32_t.
constexpr uint32_t ms(uint32_t value)
{
	return value * 1000u;
}

/// Convert seconds to microseconds. The result must fit in uint32_t.
constexpr uint32_t seconds(uint32_t value)
{
	return value * 1000000u;
}

} // namespace mhx::time

namespace mhx
{

/// A signed interval in microseconds. Arithmetic saturates at INT32_MIN and INT32_MAX.
/// Use `using namespace mhx;` or `using namespace mhx::literals;` for values such as `-5_ms` and `1_s`.
class TimeDelta
{
public:
	/// A zero interval.
	constexpr TimeDelta() = default;

	/// Wrap a signed microsecond count.
	constexpr explicit TimeDelta(int32_t microseconds) : m_us(microseconds)
	{
	}

	/// Signed microseconds.
	constexpr int32_t us() const
	{
		return m_us;
	}

	/// Whole milliseconds, truncated toward zero.
	constexpr int32_t ms() const
	{
		return m_us / 1000;
	}

	/// Whole seconds, truncated toward zero.
	constexpr int32_t seconds() const
	{
		return m_us / 1000000;
	}

	/// Compare signed intervals.
	constexpr bool operator==(const TimeDelta &) const = default;
	constexpr int operator<=>(TimeDelta other) const
	{
		return (m_us > other.m_us) - (m_us < other.m_us);
	}

	/// Reverse an offset.
	constexpr TimeDelta operator-() const
	{
		return saturated(-int64_t(m_us));
	}

	constexpr TimeDelta operator+(TimeDelta other) const
	{
		return saturated(int64_t(m_us) + other.m_us);
	}

	constexpr TimeDelta operator-(TimeDelta other) const
	{
		return saturated(int64_t(m_us) - other.m_us);
	}

	constexpr TimeDelta &operator+=(TimeDelta other)
	{
		return *this = *this + other;
	}

	constexpr TimeDelta &operator-=(TimeDelta other)
	{
		return *this = *this - other;
	}

	/// Scale by an integer, e.g. `beats * 500_ms`.
	constexpr TimeDelta operator*(int32_t factor) const
	{
		return saturated(int64_t(m_us) * factor);
	}

	friend constexpr TimeDelta operator*(int32_t factor, TimeDelta delta)
	{
		return delta * factor;
	}

	/// Divide by a nonzero integer, truncating fractional microseconds toward zero.
	constexpr TimeDelta operator/(int32_t divisor) const
	{
		if (m_us == INT32_MIN && divisor == -1)
			return TimeDelta(INT32_MAX);
		return TimeDelta(m_us / divisor);
	}

private:
	static constexpr TimeDelta saturated(int64_t us)
	{
		return TimeDelta(static_cast<int32_t>(clamp<int64_t>(us, INT32_MIN, INT32_MAX)));
	}

	int32_t m_us = 0;
};

/// A point on the wrapping 32-bit microsecond clock. Zero is a valid timestamp.
/// Keep timestamps within INT32_MAX microseconds of each other for comparisons and differences.
class Timestamp
{
public:
	/// The clock value zero.
	constexpr Timestamp() = default;

	/// Wrap a raw clock reading, e.g. a button edge's `m_time_us`.
	constexpr explicit Timestamp(uint32_t microseconds) : m_us(microseconds)
	{
	}

	/// Raw microseconds modulo 2^32.
	constexpr uint32_t us() const
	{
		return m_us;
	}

	constexpr bool operator==(const Timestamp &) const = default;

	/// True if the supplied clock reading has reached or passed this deadline.
	constexpr bool reached(Timestamp now) const
	{
		return time::reached(now.m_us, m_us);
	}

	/// Test this deadline against the live clock.
	bool reached() const
	{
		return reached(Timestamp(time::now_us()));
	}

	/// Shift a timestamp by a signed interval, wrapping with the hardware clock.
	constexpr Timestamp operator+(TimeDelta delta) const
	{
		return Timestamp(m_us + static_cast<uint32_t>(delta.us()));
	}

	friend constexpr Timestamp operator+(TimeDelta delta, Timestamp stamp)
	{
		return stamp + delta;
	}

	constexpr Timestamp operator-(TimeDelta delta) const
	{
		return Timestamp(m_us - static_cast<uint32_t>(delta.us()));
	}

	constexpr Timestamp &operator+=(TimeDelta delta)
	{
		return *this = *this + delta;
	}

	constexpr Timestamp &operator-=(TimeDelta delta)
	{
		return *this = *this - delta;
	}

	/// Signed difference across clock wrap. `deadline - now` is negative when overdue.
	constexpr TimeDelta operator-(Timestamp other) const
	{
		return TimeDelta(static_cast<int32_t>(m_us - other.m_us));
	}

private:
	uint32_t m_us = 0;
};

namespace time
{

/// Sample the live monotonic clock.
inline Timestamp now()
{
	return Timestamp(now_us());
}

/// Return the timestamp captured at the start of this iteration.
inline Timestamp loop()
{
	return Timestamp(loop_us());
}

/// Compare two timestamps across clock wrap.
constexpr bool reached(Timestamp now, Timestamp deadline)
{
	return deadline.reached(now);
}

} // namespace time

namespace detail
{

/// Reject out-of-range literals before multiplication, even for very large unsigned inputs.
consteval TimeDelta time_literal(unsigned long long value, unsigned scale)
{
	if (value > INT32_MAX / scale)
		__builtin_trap(); // Time literal exceeds INT32_MAX microseconds.
	return TimeDelta(static_cast<int32_t>(value * scale));
}

} // namespace detail

inline namespace literals
{

/// Microseconds, e.g. `250_us`.
consteval TimeDelta operator""_us(unsigned long long value)
{
	return detail::time_literal(value, 1);
}

/// Milliseconds, e.g. `-5_ms`.
consteval TimeDelta operator""_ms(unsigned long long value)
{
	return detail::time_literal(value, 1000);
}

/// Seconds, e.g. `2_s`.
consteval TimeDelta operator""_s(unsigned long long value)
{
	return detail::time_literal(value, 1000000);
}

/// Minutes, e.g. `1_min`.
consteval TimeDelta operator""_min(unsigned long long value)
{
	return detail::time_literal(value, 60000000);
}

} // namespace literals

} // namespace mhx

#endif // MHX_TIME_HPP
