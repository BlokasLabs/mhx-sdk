/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_SDK_DEVICE_HPP
#define MHX_SDK_DEVICE_HPP

#include <mhx-runtime/diagnostics.h>

namespace mhx::detail
{

/// The device and app profile cannot change during a launch.
inline const mhx_device_info_t &device()
{
	static const mhx_device_info_t INFO = []
	{
		mhx_device_info_t result{};
		mhx_get_device_info(&result);
		return result;
	}();
	return INFO;
}

} // namespace mhx::detail

#endif // MHX_SDK_DEVICE_HPP
