/*
 * Copyright (C) 2026-2027 Vilniaus Blokas UAB, https://blokas.io/
 * Licensed under the MHX SDK License 1.0.
 * See LICENSE.md in the SDK root.
 */

#include <mhx/button.hpp>
#include <mhx-runtime/button.h>

namespace mhx
{

bool button_pressed()
{
	return mhx_button_pressed() > 0;
}

int read_button_edge(ButtonEdge &edge)
{
	mhx_button_edge_t raw;
	const int         n = mhx_button_read_edge(&raw);
	if (n > 0)
		edge = {raw.time_us, raw.pressed != 0, (raw.flags & MHX_BUTTON_RESYNC) != 0};
	return n;
}

int read_button_edge(bool &pressed)
{
	ButtonEdge edge;
	int        n;
	do
	{
		n = read_button_edge(edge);
	} while (n > 0 && edge.m_resync);
	if (n > 0)
		pressed = edge.m_pressed;
	return n;
}

} // namespace mhx
