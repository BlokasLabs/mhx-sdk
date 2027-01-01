/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

/* Each USB cable echoes to itself. Save the velocity ceiling with 's'.
   Version 2 adds an adjustable floor without changing the preset ID. */
#include <mhx-runtime/console.h>
#include <mhx-runtime/log.h>
#include <mhx/midi_output.h>
#include <mhx/midi_reader.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/migration.h>
#include <mhx-runtime/storage.h>
#include <mhx-runtime/wait.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>

enum
{
	PRESET = 0x1000
};
typedef struct
{
	uint8_t ceiling;
#if PRESET_VERSION == 2
	uint8_t floor;
#endif
} preset_t;

static preset_t s_preset = {.ceiling = 100};

#if PRESET_VERSION == 2
int mhx_migrate(const mhx_migration_t *source)
{
	if (source->version != 1 || mhx_storage_init())
		return -1;
	int n = mhx_migration_record_read(source, PRESET, &s_preset.ceiling, 1);
	if (n == MHX_STORAGE_NOT_FOUND)
		return 0;
	if (n != 1 || !s_preset.ceiling || s_preset.ceiling > 127)
		return -1;
	s_preset.floor = 1;
	return mhx_storage_write(PRESET, &s_preset, sizeof(s_preset));
}
#endif

static unsigned floor_velocity(void)
{
#if PRESET_VERSION == 2
	return s_preset.floor;
#else
	return 1;
#endif
}

static void report(const char *state)
{
	char text[80];
	int  n = snprintf(
		text,
		sizeof(text),
		"preset v%d floor=%u ceiling=%u %s\r\n",
		PRESET_VERSION,
		floor_velocity(),
		(unsigned)s_preset.ceiling,
		state
	);
	if (n > 0 && (size_t)n < sizeof(text))
		mhx_console_try_write(text, n);
}

static int save_step(void)
{
	int result = mhx_storage_step();
	if (result == 1)
		mhx_log_info("Preset saved.");
	else if (result < 0)
		mhx_log_error("Could not save the preset.");
	return result;
}

static mhx_usb_midi_event_reader_t s_reader;
static mhx_midi_event_t            s_output;
static bool                        s_pending;

static int route(void)
{
	for (unsigned i = 0; i < MHX_MIDI_MAX_BATCH; ++i)
	{
		if (!s_pending)
		{
			int n = mhx_usb_midi_read_event(&s_reader, &s_output, NULL);
			if (n <= 0)
				return n;
			if (mhx_midi_port(&s_output) >= MHX_USB_MIDI_PORT_A + MHX_APP_USB_MIDI_OUTPUTS)
				continue;
			/* A zero-velocity Note On is a release. */
			if (mhx_midi_classify(&s_output) == MHX_MIDI_NOTE_ON)
			{
				if (s_output.data[2] > s_preset.ceiling)
					s_output.data[2] = s_preset.ceiling;
				if (s_output.data[2] < floor_velocity())
					s_output.data[2] = floor_velocity();
			}
			s_pending = true;
		}
		int n = mhx_midi_send_event(&s_output);
		if (n == -EAGAIN)
			return 0;
		if (n < 0)
			return n;
		s_pending = false;
	}
	return 0;
}

int main(void)
{
	if (mhx_storage_init())
		return 1;
#if PRESET_VERSION == 2
	s_preset.floor = 1;
#endif
	int n = mhx_storage_read(PRESET, &s_preset, sizeof(s_preset));
	if ((n != MHX_STORAGE_NOT_FOUND && n != sizeof(s_preset)) || !floor_velocity() ||
		floor_velocity() > s_preset.ceiling || s_preset.ceiling > 127)
		return 1;
	bool saving = false;
	mhx_log_info(
		"Preset v%d velocity range %u-%u. In 'mhx console', use +/- to edit and s to save.",
		PRESET_VERSION,
		floor_velocity(),
		(unsigned)s_preset.ceiling
	);
	report("ready");
	for (;;)
	{
		mhx_events_t mask = MHX_CONSOLE_READABLE | MHX_CONSOLE_CHANGED | MHX_STOP_REQUESTED;
		if (MHX_APP_USB_MIDI_INPUTS)
			mask |= s_pending ? MHX_USB_WRITABLE : MHX_USB_READABLE;
		bool buffered = !s_pending && mhx_usb_midi_reader_pending(&s_reader);
		/* Continue work during silence. Give MIDI the first turn each time. */
		mhx_events_t ready = buffered || saving ? mhx_poll(mask) : mhx_wait_forever(mask);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
		{
			/* Try to finish a requested save before the host backs up the app.
			   If the stop deadline expires, the last published preset survives. */
			if (!saving)
				return 0;
			do
				n = save_step();
			while (!n);
			return n < 0;
		}
		if (MHX_APP_USB_MIDI_INPUTS && route() < 0)
			return 1;
		if ((ready & MHX_CONSOLE_CHANGED) && mhx_console_open())
			report("ready");
		char c;
		if ((ready & MHX_CONSOLE_READABLE) && mhx_console_try_read(&c, 1) == 1)
		{
			if (c == '+' && s_preset.ceiling < 127)
				++s_preset.ceiling;
			if (c == '-' && s_preset.ceiling > floor_velocity())
				--s_preset.ceiling;
#if PRESET_VERSION == 2
			if (c == ']' && s_preset.floor < s_preset.ceiling)
				++s_preset.floor;
			if (c == '[' && s_preset.floor > 1)
				--s_preset.floor;
#endif
			if (c == 's' && !saving)
			{
				if (mhx_storage_begin_write(PRESET, &s_preset, sizeof(s_preset)))
				{
					mhx_log_error("Could not start saving the preset.");
					return 1;
				}
				saving = true;
			}
			if (c != 's')
				report(saving ? "saving" : "ready");
		}
		if (saving)
		{
			int result = save_step();
			if (result < 0)
				return 1;
			if (result == 1)
			{
				saving = false;
				report("saved");
			}
		}
	}
}
