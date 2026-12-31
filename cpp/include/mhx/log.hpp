/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_LOG_HPP
#define MHX_LOG_HPP

/// Format a line in the retained app log. Each message includes a final LF and is
/// truncated at 256 bytes. Uses printf formatting.
namespace mhx::log
{

void trace(const char *format, ...) __attribute__((format(printf, 1, 2)));
void debug(const char *format, ...) __attribute__((format(printf, 1, 2)));
void info(const char *format, ...) __attribute__((format(printf, 1, 2)));
void warn(const char *format, ...) __attribute__((format(printf, 1, 2)));
void error(const char *format, ...) __attribute__((format(printf, 1, 2)));

} // namespace mhx::log

#endif // MHX_LOG_HPP
