/*
object_hints.h - marks the entities that the player can use
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once
#include <vector>
#include <string>

class CBasePlayer;
class CBaseEntity;
struct object_hint_t;
struct hint_visual_t;

// what the client has been told
struct shown_hint_t
{
	int			entity;
	const hint_visual_t *visual;	// of the loaded file
	Vector		offset;		// from the origin of the entity
	float		size;
};

void ObjectHints_Load( void );		// for each map
void ObjectHints_Update( CBasePlayer *pPlayer );
