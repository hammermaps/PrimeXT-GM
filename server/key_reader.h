/*
key_reader.h - reads the keys of an entity by the type of the member
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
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
