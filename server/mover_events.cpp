/*
 * Keys that several moving brush entities have in common.
 * Copyright (C) 2026 PrimeXT contributors
 * Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
 * Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
 * SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "mover_events.h"

static const char *g_moverEventKeys[MOVER_EVENTS] =
{
	"fireonstart", "fireonstop", "fireonopening", "fireonclosing", "fireonopened", "fireonclosed",
};

bool mover_events_t::KeyValue( const KeyValueData *pkvd )
{
	for( int i = 0; i < MOVER_EVENTS; i++ )
	{
		const size_t length = Q_strlen( g_moverEventKeys[i] );
		if( Q_strncmp( pkvd->szKeyName, g_moverEventKeys[i], length ))
			continue;

		if( !pkvd->szKeyName[length] )
		{
			target[i] = ALLOC_STRING( pkvd->szValue );
			return true;
		}
		if( FStrEq( pkvd->szKeyName + length, "_triggerstate" ))
		{
			state[i] = Q_atoi( pkvd->szValue );
			return true;
		}
	}
	return false;
}

void mover_events_t::Fire( mover_event_e event, CBaseEntity *pActivator, CBaseEntity *pCaller ) const
{
	if( FStringNull( target[event] ))
		return;

	const USE_TYPE useType = ( state[event] == 0 ) ? USE_OFF : ( state[event] == 1 ) ? USE_ON : USE_TOGGLE;
	UTIL_FireTargets( target[event], pActivator, pCaller, useType, 0 );
}

bool lock_sound_keys_t::KeyValue( const KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "locked_sound" ))
		lockedSound = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "unlocked_sound" ))
		unlockedSound = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "locked_sentence" ))
		lockedSentence = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "unlocked_sentence" ))
		unlockedSentence = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "locked_sound_override" ))
		lockedSoundFile = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "unlocked_sound_override" ))
		unlockedSoundFile = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "locked_sentence_override" ))
		lockedSentenceName = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "unlocked_sentence_override" ))
		unlockedSentenceName = ALLOC_STRING( pkvd->szValue );
	else
		return false;
	return true;
}

void lock_sound_keys_t::Precache( locksound_t &sounds ) const
{
	// groups of sentences: access denied, security lockout, blast door, fire door, chemical door,
	// radiation door, gen containment, maintenance door, broken door
	static const char *locked[] = { "NA", "ND", "NF", "NFIRE", "NCHEM", "NRAD", "NCON", "NH", "NG" };
	// access granted and the same doors without the broken one
	static const char *unlocked[] = { "EA", "ED", "EF", "EFIRE", "ECHEM", "ERAD", "ECON", "EH" };

	if( !FStringNull( lockedSoundFile ))
		sounds.sLockedSound = UTIL_PrecacheSound( lockedSoundFile );
	else if( lockedSound )
		sounds.sLockedSound = UTIL_PrecacheSound( UTIL_ButtonSound( lockedSound ));

	if( !FStringNull( unlockedSoundFile ))
		sounds.sUnlockedSound = UTIL_PrecacheSound( unlockedSoundFile );
	else if( unlockedSound )
		sounds.sUnlockedSound = UTIL_PrecacheSound( UTIL_ButtonSound( unlockedSound ));

	if( !FStringNull( lockedSentenceName ))
		sounds.sLockedSentence = lockedSentenceName;
	else if( lockedSentence >= 1 && lockedSentence <= ARRAYSIZE( locked ))
		sounds.sLockedSentence = MAKE_STRING( locked[lockedSentence - 1] );
	else
		sounds.sLockedSentence = NULL_STRING;

	if( !FStringNull( unlockedSentenceName ))
		sounds.sUnlockedSentence = unlockedSentenceName;
	else if( unlockedSentence >= 1 && unlockedSentence <= ARRAYSIZE( unlocked ))
		sounds.sUnlockedSentence = MAKE_STRING( unlocked[unlockedSentence - 1] );
	else
		sounds.sUnlockedSentence = NULL_STRING;
}
