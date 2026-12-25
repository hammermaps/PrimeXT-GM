/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
***/

#include "player_entity.h"
#include "key_reader.h"
#include "locus.h"
#include "user_messages.h"

#define SF_JOURNAL_REPEATABLE		BIT( 0 )
#define SF_JOURNAL_DONT_NOTIFY	BIT( 1 )

// writes a text into a section of the journal, without a text the section gets empty
class CGameJournal : public CPointEntity
{
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		if( FStringNull( pev->netname ))
			ALERT( at_warning, "%s \"%s\" has no section\n", GetClassname(), GetTargetname( ));
		else if( CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator, false ))
			pPlayer->AddJournalRecord( pev->netname, pev->message, !FBitSet( pev->spawnflags, SF_JOURNAL_DONT_NOTIFY ));
		if( !FBitSet( pev->spawnflags, SF_JOURNAL_REPEATABLE ))
			UTIL_Remove( this );
	}
};

LINK_ENTITY_TO_CLASS( game_journal, CGameJournal );

#define SF_MESSAGEBOX_ALL_PLAYERS	BIT( 0 )

// shows a longer text in a window
class CGameMessageBox : public CPointEntity
{
	DECLARE_CLASS( CGameMessageBox, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadStringKey( pkvd, "position", pev->netname ) && !ReadKey( pkvd, "distance", pev->frags ))
			BaseClass::KeyValue( pkvd );
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		if( FStringNull( pev->message ))
		{
			ALERT( at_warning, "%s \"%s\" has no message\n", GetClassname(), GetTargetname( ));
			return;
		}
		if( !FBitSet( pev->spawnflags, SF_MESSAGEBOX_ALL_PLAYERS ))
		{
			Show( UTIL_TargetPlayer( pActivator ));
			return;
		}
		for( int i = 1; i <= gpGlobals->maxClients; i++ )
			Show( (CBasePlayer *)UTIL_PlayerByIndex( i ));
	}

private:
	void Show( CBasePlayer *pPlayer )
	{
		Vector origin = GetAbsOrigin();
		if( !pPlayer || ( !FStringNull( pev->netname ) && !TryCalcLocus_Position( this, pPlayer, STRING( pev->netname ), origin )))
			return;
		if( pev->frags > 0.0f && ( origin - pPlayer->GetAbsOrigin( )).Length() > pev->frags )
			return;	// it would close at once
		pPlayer->ShowMessageBox( this, origin, pev->frags );
	}
};

LINK_ENTITY_TO_CLASS( game_messagebox, CGameMessageBox );

// tells which key belongs to a command
class CEnvHudHint : public CPointEntity
{
	DECLARE_CLASS( CEnvHudHint, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadStringKey( pkvd, "command", pev->netname ))
			BaseClass::KeyValue( pkvd );
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator );
		if( !pPlayer || ( FStringNull( pev->netname ) && FStringNull( pev->message )))
			return;
		MESSAGE_BEGIN( MSG_ONE, gmsgHudHint, NULL, pPlayer->pev );
			WRITE_STRING( STRING( pev->netname ));
			WRITE_STRING( STRING( pev->message ));
		MESSAGE_END();
	}
};

LINK_ENTITY_TO_CLASS( env_hudhint, CEnvHudHint );
