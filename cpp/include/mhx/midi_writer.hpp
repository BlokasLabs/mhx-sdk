/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#ifndef MHX_MIDI_WRITER_HPP
#define MHX_MIDI_WRITER_HPP

#include <mhx/midi_event.hpp>
#include <stddef.h>

namespace mhx
{

/// A successful write transfers ownership of a copy of the complete batch.
enum class WriteResult
{
	Accepted,
	WouldBlock, ///< Retry the unchanged event or batch later.
	Stopped,    ///< A graceful stop interrupted a wait.
	Invalid,    ///< Invalid event, unavailable destination or impossible request.
	Error       ///< Driver or wait failure.
};

/// A processor can emit one event or a whole batch through the same writer.
template <class T>
concept MidiWriter =
	requires(T &out, const MidiEvent &event, const MidiEvent *events, size_t count) {
		requires __is_same(decltype(out.try_write(event)), WriteResult);
		requires __is_same(decltype(out.try_write(events, count)), WriteResult);
	};

/// Optional interface for selecting a destination at run time. Use by reference.
class IMidiWriter
{
public:
	[[nodiscard]] WriteResult try_write(const MidiEvent &event)
	{
		return try_write(&event, 1);
	}

	/// Accept the entire MidiEvent array or leave it to the caller.
	[[nodiscard]] virtual WriteResult try_write(const MidiEvent *events, size_t count) = 0;

	// C++ cannot index an array of derived events through a pointer to the base.
	template <class T> WriteResult try_write(const T *, size_t) = delete;

protected:
	~IMidiWriter() = default;
};

/// Non-owning adapter. The writer must outlive the adapter.
template <MidiWriter Writer> class MidiWriterAdapter final : public IMidiWriter
{
public:
	explicit MidiWriterAdapter(Writer &writer) : m_writer(writer)
	{
	}
	using IMidiWriter::try_write;
	[[nodiscard]] WriteResult try_write(const MidiEvent *events, size_t count) override
	{
		return m_writer.try_write(events, count);
	}

private:
	Writer &m_writer;
};

} // namespace mhx

#endif // MHX_MIDI_WRITER_HPP
