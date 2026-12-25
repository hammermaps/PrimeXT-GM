/*
trigger_audio.cpp - starts and stops music for the player that activates it
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "client.h"

#define SF_TRIGGER_AUDIO_REMOVE_ON_FIRE	BIT( 0 )
#define SF_TRIGGER_AUDIO_LOOPED		BIT( 1 )

class CTriggerAudio : public CPointEntity
{
	DECLARE_CLASS( CTriggerAudio, CPointEntity );
public:
	STATE GetState( void ) override { return m_playing ? STATE_ON : STATE_OFF; }
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	BOOL m_playing = FALSE;
};

LINK_ENTITY_TO_CLASS( trigger_audio, CTriggerAudio );
LINK_ENTITY_TO_CLASS( trigger_mp3audio, CTriggerAudio );	// name in halflife-featureful

BEGIN_DATADESC( CTriggerAudio )
	DEFINE_FIELD( m_playing, FIELD_BOOLEAN ),
END_DATADESC()

void CTriggerAudio::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *player = pActivator && pActivator->IsPlayer() ? pActivator : NULL;
	if( !player && gpGlobals->maxClients == 1 )
		player = UTIL_PlayerByIndex( 1 );
	if( !player || FBitSet( player->pev->flags, FL_FAKECLIENT ))
		return;

	// without a file it stops the music of any other entity
	const bool start = !FStringNull( pev->message ) && useType != USE_OFF && ( useType == USE_ON || !m_playing );
	if( start && strpbrk( GetMessage(), "\";\r\n" ))
	{
		ALERT( at_error, "%s \"%s\": invalid file name\n", GetClassname(), GetTargetname( ));
		return;
	}
	m_playing = start;

	// the engine keeps the music in saved games
	if( !start )
	{
		CLIENT_COMMAND( player->edict(), "music\n" );
		return;
	}

	if( FBitSet( pev->spawnflags, SF_TRIGGER_AUDIO_LOOPED ))
		CLIENT_COMMAND( player->edict(), "music \"%s\" \"%s\"\n", GetMessage(), GetMessage( ));
	else
		CLIENT_COMMAND( player->edict(), "music \"%s\"\n", GetMessage( ));

	if( FBitSet( pev->spawnflags, SF_TRIGGER_AUDIO_REMOVE_ON_FIRE ))
		UTIL_Remove( this );
}
