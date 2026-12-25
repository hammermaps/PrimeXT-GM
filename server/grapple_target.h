/*
grapple_target.h - what the barnacle grapple can hold
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

class CBaseEntity;

enum grapple_size_t
{
	GRAPPLE_NOT_A_TARGET = 0,
	GRAPPLE_SMALL,		// comes to the player
	GRAPPLE_MEDIUM,		// the player comes to it
	GRAPPLE_LARGE,
	GRAPPLE_FIXED		// the same, but to the place that was hit
};

grapple_size_t Grapple_SizeOf( CBaseEntity *entity );
