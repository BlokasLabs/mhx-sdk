/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

/* A counter that survives ordinary launches, reset on each fresh install. */
#include <mhx-runtime/log.h>
#include <mhx-runtime/storage.h>
#include <mhx-runtime/wait.h>
#include <stdio.h>

int main(void)
{
	if (mhx_storage_init())
		return 1;
	uint32_t launches = 0;
	int      result = mhx_storage_read(0, &launches, sizeof(launches));
	if (result != MHX_STORAGE_NOT_FOUND && result != sizeof(launches))
		return 1;
	++launches;
	if (mhx_storage_write(0, &launches, sizeof(launches)))
		return 1;
	mhx_log_info("Launch %lu since installation.", (unsigned long)launches);
	for (;;)
	{
		printf("Launch %lu since installation\r\n", (unsigned long)launches);
		fflush(stdout);
		mhx_events_t ready = mhx_wait_forever(MHX_CONSOLE_CHANGED | MHX_STOP_REQUESTED);
		if (ready & MHX_WAIT_ERROR)
			return 1;
		if (ready & MHX_STOP_REQUESTED)
			return 0;
	}
}
