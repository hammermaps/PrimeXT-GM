/*
player_abilities.h - abilities that a map can take away from the player (player_capabilities)
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK

The server sends them in the physics info string, so that the predicted movement and weapons of the client know them.
The numbers are those of halflife-featureful.
*/

#pragma once

#define PLAYER_ABILITIES_KEY		"nocap"		// key of the physics info string

enum
{
	PLAYER_SUPPRESS_ATTACK	= 1 << 0,
	PLAYER_SUPPRESS_JUMP	= 1 << 1,
	PLAYER_SUPPRESS_DUCK	= 1 << 2,
	PLAYER_SUPPRESS_STEP_SOUND	= 1 << 3,
	PLAYER_SUPPRESS_MOVEMENT	= 1 << 4,
	PLAYER_SUPPRESS_USE	= 1 << 5,
	PLAYER_SUPPRESS_SAVE	= 1 << 7,
};
