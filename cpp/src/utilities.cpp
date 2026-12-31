/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/time.hpp>
#include <mhx/log.hpp>
#include <mhx-runtime/log.h>
#include <mhx-runtime/time.h>

namespace mhx::time
{

uint32_t now_us()
{
	return mhx_time_now_us();
}
uint32_t loop_us()
{
	return mhx_time_loop_us();
}

} // namespace mhx::time

namespace mhx::log
{

void trace(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	mhx_log_vprintf(MHX_LOG_TRACE, format, args);
	va_end(args);
}

void debug(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	mhx_log_vprintf(MHX_LOG_DEBUG, format, args);
	va_end(args);
}

void info(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	mhx_log_vprintf(MHX_LOG_INFO, format, args);
	va_end(args);
}

void warn(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	mhx_log_vprintf(MHX_LOG_WARN, format, args);
	va_end(args);
}

void error(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	mhx_log_vprintf(MHX_LOG_ERROR, format, args);
	va_end(args);
}

} // namespace mhx::log
