/*
warpball.h - teleport effects by name, from templates/warpball.json
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once
#include "cbase.h"
#include "warpball_set.h"

void Warpballs_Init( void );	// registers the command "dump_warpballs"
void Warpballs_Load( void );	// for every map, before the first entity

// The name is that of a template or of a list of templates by class. NULL if there is none.
const warpball_t *Warpballs_Find( string_t name, const char *className );
void Warpballs_Precache( const warpball_t &warpball );
void Warpballs_Play( const warpball_t &warpball, const Vector &origin, CBaseEntity *pSoundEntity );
