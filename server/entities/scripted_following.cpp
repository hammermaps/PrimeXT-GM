/*
scripted_following.cpp - lets an ally follow the player or stay
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "key_reader.h"
#include "talkmonster.h"

#define SF_FOLLOWING_ONCE		BIT( 0 )
#define BUSY_RETRY_TIME		0.1f

class CScriptedFollowing : public CPointEntity
{
	DECLARE_CLASS( CScriptedFollowing, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void Think( void ) override;

	DECLARE_DATADESC();

private:
	void Apply( void );

	string_t	m_iszEntity = iStringNull;
	string_t	m_onStart = iStringNull;
	string_t	m_onStop = iStringNull;
	int	m_mode = 0;	// 1 start, -1 stop, 0 depends on how it is used
	int	m_useType = USE_TOGGLE;
	EHANDLE	m_hPlayer;
};

LINK_ENTITY_TO_CLASS( scripted_following, CScriptedFollowing );

BEGIN_DATADESC( CScriptedFollowing )
	DEFINE_KEYFIELD( m_iszEntity, FIELD_STRING, "entity" ),
	DEFINE_KEYFIELD( m_onStart, FIELD_STRING, "on_start_following" ),
	DEFINE_KEYFIELD( m_onStop, FIELD_STRING, "on_stop_following" ),
	DEFINE_KEYFIELD( m_mode, FIELD_INTEGER, "use_type" ),
	DEFINE_FIELD( m_useType, FIELD_INTEGER ),
	DEFINE_FIELD( m_hPlayer, FIELD_EHANDLE ),
END_DATADESC()

void CScriptedFollowing::KeyValue( KeyValueData *pkvd )
{
	if ( !ReadStringKey( pkvd, "entity", m_iszEntity ) && !ReadStringKey( pkvd, "on_start_following", m_onStart )
		&& !ReadStringKey( pkvd, "on_stop_following", m_onStop ) && !ReadKey( pkvd, "use_type", m_mode ))
		BaseClass::KeyValue( pkvd );
}

void CScriptedFollowing::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *pPlayer = ( pActivator && pActivator->IsPlayer( )) ? pActivator : UTIL_PlayerByIndex( 1 );
	if ( !pPlayer || !pPlayer->IsAlive( ))
		return;

	m_hPlayer = pPlayer;
	m_useType = m_mode > 0 ? USE_ON : m_mode < 0 ? USE_OFF : useType;
	DontThink();
	Apply();
}

void CScriptedFollowing::Think( void )
{
	CBaseEntity *pPlayer = m_hPlayer;
	if ( pPlayer && pPlayer->IsAlive( ))
		Apply();
}

void CScriptedFollowing::Apply( void )
{
	CBaseEntity *pPlayer = m_hPlayer;
	CBaseEntity *pEntity = NULL;
	CTalkMonster *pTalker = NULL;

	while ( !pTalker && ( pEntity = UTIL_FindEntityByTargetname( pEntity, STRING( m_iszEntity ), pPlayer )) != NULL )
		pTalker = pEntity->MyTalkMonsterPointer();
	if ( !pTalker )
	{
		ALERT( at_warning, "%s \"%s\": no monster \"%s\" that can follow\n", GetClassname(), GetTargetname(), STRING( m_iszEntity ));
		return;
	}

	const CTalkMonster::FOLLOW_RESULT result = pTalker->ScriptedFollow( pPlayer, (USE_TYPE)m_useType );
	if ( result == CTalkMonster::FOLLOW_BUSY && m_useType == USE_ON )
	{
		SetNextThink( BUSY_RETRY_TIME );	// a script doesn't let it go yet
		return;
	}
	if ( result == CTalkMonster::FOLLOW_STARTED )
		UTIL_FireTargets( m_onStart, pPlayer, this, USE_TOGGLE, 0 );
	else if ( result == CTalkMonster::FOLLOW_STOPPED )
		UTIL_FireTargets( m_onStop, pPlayer, this, USE_TOGGLE, 0 );

	if ( FBitSet( pev->spawnflags, SF_FOLLOWING_ONCE ))
		UTIL_Remove( this );
}
