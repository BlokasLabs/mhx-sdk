/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_ALGORITHM_HPP
#define MHX_ALGORITHM_HPP

namespace mhx
{

/// Return the value limited to the inclusive range [low, high].
/// Supply bounds in ascending order. The result is a copy, safe with temporaries.
template <class T> [[nodiscard]] constexpr T clamp(T value, T low, T high)
{
	return value < low ? low : high < value ? high : value;
}

} // namespace mhx

#endif // MHX_ALGORITHM_HPP
