/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx-runtime/console.h>
#include <mhx-runtime/usb_midi.h>
#include <mhx-runtime/wait.h>
#include <stdio.h>

int main(void)
{
	/* Hello never reads MIDI. After 5 ms let the host keep sending. */
	if (MHX_APP_USB_MIDI_INPUTS && mhx_usb_midi_set_all_inputs_backpressure_us(MHX_MS(5)))
		return 1;
	setvbuf(stdout, NULL, _IONBF, 0);
	setvbuf(stderr, NULL, _IONBF, 0);
	printf("Hello from MHX userspace!\r\n");
	fprintf(stderr, "Hello from MHX stderr! Type a line in 'mhx console' to echo it back.\n");
	/* Accept CR, LF and CRLF from ordinary terminals. Waiting on both
	   events lets mhx stop wake the app even with no console input. */
	char   line[128];
	size_t used = 0;
	bool   previous_cr = false;
	bool   truncated = false;
	for (;;)
	{
		mhx_events_t ready = mhx_wait_forever(MHX_CONSOLE_READABLE | MHX_STOP_REQUESTED);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
		unsigned char ch;
		int           n = mhx_console_try_read(&ch, 1);
		if (n < 0)
			return 1;
		if (!n)
			continue;
		if (ch == '\r' || ch == '\n')
		{
			if (!(previous_cr && ch == '\n'))
			{
				line[used] = '\0';
				printf("Echo: %s%s\r\n", line, truncated ? " [truncated]" : "");
				used = 0;
				truncated = false;
			}
			previous_cr = ch == '\r';
		}
		else
		{
			previous_cr = false;
			if (used + 1 < sizeof(line))
				line[used++] = (char)ch;
			else
				truncated = true;
		}
	}
}
