/*
locus.h - values that map logic asks from other entities: positions, directions, numbers and colors
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK

A key with such a value has either the value itself ("10", "1 2 3", "1..5" for a random number,
"0 0 0 .. 8 8 8" for a random vector) or the name of an entity that is asked for it. "*locus" and
"!activator" mean the activator. All functions return false if there is no value.
*/

#pragma once
#include "cbase.h"
#include "locus_math.h"

// "asker" is named in error messages, "locus" is the activator
bool TryCalcLocus_Position( CBaseEntity *asker, CBaseEntity *locus, const char *text, Vector &result );
bool TryCalcLocus_Velocity( CBaseEntity *asker, CBaseEntity *locus, const char *text, Vector &result );
bool TryCalcLocus_Color( CBaseEntity *asker, CBaseEntity *locus, const char *text, Vector &result );
bool TryCalcLocus_Ratio( CBaseEntity *asker, CBaseEntity *locus, const char *text, float &result );

// limits a value to optional borders, which can be names as well
bool Locus_Clamp( CBaseEntity *asker, CBaseEntity *locus, float &value, string_t min, string_t max, int policy );

// kind of a vector value in the key vector_type
// place of an effect: that of the entity itself if the key is empty
inline bool TryCalcLocus_Place( CBaseEntity *asker, CBaseEntity *locus, string_t place, Vector &result )
{
	result = asker->GetAbsOrigin();
	return FStringNull( place ) || TryCalcLocus_Position( asker, locus, STRING( place ), result );
}

enum { LOCUS_VELOCITY = 0, LOCUS_POSITION, LOCUS_COLOR };
bool TryCalcLocus_Vector( CBaseEntity *asker, CBaseEntity *locus, const char *text, Vector &result, int type );

// attachment of a studio model, false for other entities
bool Locus_Attachment( CBaseEntity *asker, CBaseEntity *entity, int number, Vector &origin, Vector &angles );
