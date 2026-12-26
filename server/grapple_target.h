/*
grapple_target.h - what the barnacle grapple can hold
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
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
