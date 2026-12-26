/*
key_reader.h - reads the keys of an entity by the type of the member
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once
#include "extdll.h"
#include "util.h"

// Every function returns false if the key has another name.
// string_t is an int, so strings need an own name
inline bool ReadStringKey( KeyValueData *pkvd, const char *name, string_t &value )
{
	if ( !FStrEq( pkvd->szKeyName, name ))
		return false;
	value = ALLOC_STRING( pkvd->szValue );
	pkvd->fHandled = TRUE;
	return true;
}

inline bool ReadKey( KeyValueData *pkvd, const char *name, int &value )
{
	if ( !FStrEq( pkvd->szKeyName, name ))
		return false;
	value = Q_atoi( pkvd->szValue );
	pkvd->fHandled = TRUE;
	return true;
}

inline bool ReadKey( KeyValueData *pkvd, const char *name, float &value )
{
	if ( !FStrEq( pkvd->szKeyName, name ))
		return false;
	value = Q_atof( pkvd->szValue );
	pkvd->fHandled = TRUE;
	return true;
}
