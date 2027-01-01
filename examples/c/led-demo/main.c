/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx-runtime/console.h>
#include <mhx-runtime/led.h>
#include <mhx-runtime/log.h>
#include <mhx-runtime/wait.h>
#include <stdio.h>

int main(void)
{
	uint16_t leds = MHX_LED_MASK_STATUS;
	mhx_log_info("Run 'mhx console' and press 1 or 0 to turn the Status LED on or off.");
	setvbuf(stdout, NULL, _IONBF, 0);
	printf(
		"LED demo (Status selected)\r\n"
		"a-d select IN A-D, A-D select OUT A-D, s selects Status, * selects all\r\n"
		"g/m = activity/manual mode, +/- = user value on/off, x/n = XOR on/off\r\n"
		"1/0 = force on/off (manual, XOR off), p = print masks, q = quit\r\n"
	);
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
		int result;
		if (ch >= 'a' && ch <= 'd')
			leds = MHX_LED_MASK_IN_A << (ch - 'a');
		else if (ch >= 'A' && ch <= 'D')
			leds = MHX_LED_MASK_OUT_A << (ch - 'A');
		else if (ch == 's')
			leds = MHX_LED_MASK_STATUS;
		else if (ch == '*')
			leds = MHX_LED_MASK_ALL;
		else
		{
			switch (ch)
			{
			case 'g':
			case 'm':
				result = mhx_led_set_activity_mode(leds, ch == 'g' ? leds : 0);
				break;
			case '+':
			case '-':
				result = mhx_led_set_manual_value(leds, ch == '+' ? leds : 0);
				break;
			case 'x':
			case 'n':
				result = mhx_led_set_inverted(leds, ch == 'x' ? leds : 0);
				break;
			case '1':
			case '0':
				if (mhx_led_set_manual_value(leds, ch == '1' ? leds : 0) < 0 ||
					mhx_led_set_inverted(leds, 0) < 0)
				{
					printf("LED update failed\r\n");
					return 1;
				}
				result = mhx_led_set_activity_mode(leds, 0);
				break;
			case 'p':
			{
				int manual = mhx_led_get_manual_values();
				int activity = mhx_led_get_activity_modes();
				int inverted = mhx_led_get_inversions();
				if (manual < 0 || activity < 0 || inverted < 0)
					return 1;
				printf(
					"manual=%03x activity=%03x inverted=%03x\r\n",
					(unsigned)manual,
					(unsigned)activity,
					(unsigned)inverted
				);
				continue;
			}
			case 'q':
				return 0;
			case '\r':
			case '\n':
				continue;
			default:
				printf("Unknown key\r\n");
				continue;
			}
			if (result < 0)
			{
				printf("LED update failed\r\n");
				return 1;
			}
			printf("Updated %c\r\n", ch);
			continue;
		}
		printf("Selected %c\r\n", ch);
	}
}
