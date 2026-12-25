/*
object_hints.h - marks the entities that the player can use
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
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
