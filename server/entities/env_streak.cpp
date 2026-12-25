/*
env_streak.cpp - burst of glowing tracers
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"
#include "user_messages.h"

#define SF_STREAK_ONCE		1
#define SF_STREAK_DIRECTED	2

class CEnvStreak : public CPointEntity
{
	DECLARE_CLASS( CEnvStreak, CPointEntity );
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();

private:
	int		m_iCount, m_iRandomness, m_iColor, m_iType;
	float	m_flMinLife, m_flMaxLife;
};

LINK_ENTITY_TO_CLASS( env_streak, CEnvStreak );

BEGIN_DATADESC( CEnvStreak )
	DEFINE_KEYFIELD( m_iCount, FIELD_INTEGER, "count" ),
	DEFINE_KEYFIELD( m_iRandomness, FIELD_INTEGER, "randomness" ),
	DEFINE_KEYFIELD( m_iColor, FIELD_INTEGER, "tracer_color" ),
	DEFINE_KEYFIELD( m_iType, FIELD_INTEGER, "pt_type" ),
	DEFINE_KEYFIELD( m_flMinLife, FIELD_FLOAT, "minlife" ),
	DEFINE_KEYFIELD( m_flMaxLife, FIELD_FLOAT, "maxlife" ),
END_DATADESC()

void CEnvStreak::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "count" ))
		m_iCount = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "randomness" ))
		m_iRandomness = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "tracer_color" ))
		m_iColor = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "pt_type" ))
		m_iType = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "minlife" ))
		m_flMinLife = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "maxlife" ))
		m_flMaxLife = Q_atof( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CEnvStreak::Spawn( void )
{
	if( m_flMinLife <= 0.0f )
	{
		m_flMinLife = 0.1f;
		if( m_flMaxLife <= 0.0f )
			m_flMaxLife = 0.5f;
	}
	m_flMaxLife = Q_max( m_flMaxLife, m_flMinLife );
	if( m_iType <= 0 )
		m_iType = 1;	// falls
	if( pev->scale <= 0.0f )
		pev->scale = 1.0f;
}

void CEnvStreak::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Vector origin, dir = g_vecZero;
	if( !TryCalcLocus_Place( this, pActivator, pev->message, origin ))
		return;

	if( !FStringNull( pev->netname ))
	{
		if( !TryCalcLocus_Velocity( this, pActivator, STRING( pev->netname ), dir ))
			return;
	}
	else if( FBitSet( pev->spawnflags, SF_STREAK_DIRECTED ))
	{
		UTIL_MakeVectors( GetAbsAngles( ));
		dir = gpGlobals->v_forward;
	}
	dir = dir * pev->speed;

	MESSAGE_BEGIN( MSG_PVS, gmsgStreaks, origin );
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z );
		WRITE_COORD( dir.x );
		WRITE_COORD( dir.y );
		WRITE_COORD( dir.z );
		WRITE_BYTE( bound( 0, m_iColor, 11 ));
		WRITE_SHORT( bound( 0, m_iCount, 1024 ));
		WRITE_SHORT( m_iRandomness );
		WRITE_BYTE( bound( 1, (int)( m_flMinLife * 10.0f ), 255 ));
		WRITE_BYTE( bound( 1, (int)( m_flMaxLife * 10.0f ), 255 ));
		WRITE_BYTE( bound( 0, m_iType, 9 ));
		WRITE_BYTE( bound( 1, (int)( pev->scale * 10.0f ), 255 ));
	MESSAGE_END();

	if( FBitSet( pev->spawnflags, SF_STREAK_ONCE ))
		UTIL_Remove( this );
}
