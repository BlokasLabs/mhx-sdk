/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx-runtime/console.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/wait.h>
#include <stdio.h>

static void levels(void)
{
	mhx_log_trace("Trace message");
	mhx_log_debug("Debug message");
	mhx_log_info("Info message");
	mhx_log_warn("Warning message");
	mhx_log_error("Error message");
}

int main(void)
{
	levels();
	setvbuf(stdout, NULL, _IONBF, 0);
	printf("l levels, r raw, t truncated, 1/2/3 burst 16/256/4096 lines\r\n");
	for (;;)
	{
		mhx_events_t ready = mhx_wait_forever(MHX_CONSOLE_READABLE | MHX_STOP_REQUESTED);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
		unsigned char key;
		int           n = mhx_console_try_read(&key, 1);
		if (n < 0)
			return 1;
		if (!n)
			continue;
		if (key == 'l')
			levels();
		else if (key == 'r')
			mhx_log_write(MHX_LOG_INFO, "A\0B\n", 4);
		else if (key == 't')
			mhx_log_info("Long message %0300u", 1u);
		else if (key >= '1' && key <= '3')
		{
			unsigned count = 16u << (4 * (key - '1'));
			/* Exactly one 32-byte device record per line. */
			for (unsigned i = 1; i <= count; ++i)
			{
				if (i % 64 == 0 && mhx_stop_requested())
					return 0;
				mhx_log_info("Burst %04u of %04u test payload", i, count);
			}
		}
		else
			continue;
		printf("Done %c\r\n", key);
	}
}
