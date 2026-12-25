/*
env_fog.cpp - fog that can be turned on and off
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "user_messages.h"
#include "fx_flags.h"

extern DLL_GLOBAL BOOL g_fGameOver;

#define SF_FOG_ACTIVE		1
#define SF_FOG_SKY		2

enum { FOG_DEFAULT = 0, FOG_EXP, FOG_EXP2, FOG_LINEAR };

class CEnvFog : public CPointEntity
{
	DECLARE_CLASS( CEnvFog, CPointEntity );
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void Think( void );
	void UpdateOnRemove( void );
	void SendInitialState( CBaseEntity *pPlayer );
	STATE GetState( void ) { return FBitSet( pev->spawnflags, SF_FOG_ACTIVE ) ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	float Density( void ) const;
	void Turn( bool on );
	void Send( CBaseEntity *pPlayer, float fadeTime );

	float	m_flStart, m_flEnd;
	float	m_flDensity;
	float	m_flHeight;	// on the sky
	int		m_iType;
	float	m_flFadeIn, m_flFadeOut, m_flHoldTime;
};

LINK_ENTITY_TO_CLASS( env_fog, CEnvFog );

BEGIN_DATADESC( CEnvFog )
	DEFINE_KEYFIELD( m_flStart, FIELD_FLOAT, "startdist" ),
	DEFINE_KEYFIELD( m_flEnd, FIELD_FLOAT, "enddist" ),
	DEFINE_KEYFIELD( m_flDensity, FIELD_FLOAT, "density" ),
	DEFINE_KEYFIELD( m_flHeight, FIELD_FLOAT, "fog_height" ),
	DEFINE_KEYFIELD( m_iType, FIELD_INTEGER, "fogtype" ),
	DEFINE_KEYFIELD( m_flFadeIn, FIELD_FLOAT, "fadein" ),
	DEFINE_KEYFIELD( m_flFadeOut, FIELD_FLOAT, "fadeout" ),
	DEFINE_KEYFIELD( m_flHoldTime, FIELD_FLOAT, "holdtime" ),
END_DATADESC()

void CEnvFog::KeyValue( KeyValueData *pkvd )
{
	const float value = Q_atof( pkvd->szValue );
	pkvd->fHandled = TRUE;

	if( FStrEq( pkvd->szKeyName, "startdist" ))
		m_flStart = Q_max( value, 0.0f );
	else if( FStrEq( pkvd->szKeyName, "enddist" ))
		m_flEnd = value;
	else if( FStrEq( pkvd->szKeyName, "density" ))
		m_flDensity = Q_max( value, 0.0f );
	else if( FStrEq( pkvd->szKeyName, "fog_height" ))
		m_flHeight = Q_max( value, 0.0f );
	else if( FStrEq( pkvd->szKeyName, "fogtype" ))
		m_iType = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fadein" ))
		m_flFadeIn = Q_max( value, 0.0f );
	else if( FStrEq( pkvd->szKeyName, "fadeout" ))
		m_flFadeOut = Q_max( value, 0.0f );
	else if( FStrEq( pkvd->szKeyName, "holdtime" ))
		m_flHoldTime = Q_max( value, 0.0f );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CEnvFog::Spawn( void )
{
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;

	if( FStringNull( pev->targetname ))
		SetBits( pev->spawnflags, SF_FOG_ACTIVE );
	if( FBitSet( pev->spawnflags, SF_FOG_ACTIVE ) && m_flHoldTime > 0.0f )
		SetNextThink( m_flHoldTime );
}

// The renderer has one kind of fog, half of the light is lost after 1 / density units.
// The other kinds get the value with the same distance for half of the light.
float CEnvFog::Density( void ) const
{
	if( m_iType == FOG_LINEAR || m_flDensity <= 0.0f )
		return 2.0f / Q_max( m_flEnd - m_flStart, 1.0f );
	return m_flDensity * ( m_iType == FOG_EXP ? 1.4427f : 1.2011f );
}

void CEnvFog::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const bool active = FBitSet( pev->spawnflags, SF_FOG_ACTIVE ) != 0;
	if( ShouldToggle( useType, active ))
		Turn( !active );
}

void CEnvFog::Turn( bool on )
{
	if( on )
	{
		SetBits( pev->spawnflags, SF_FOG_ACTIVE );
		Send( NULL, m_flFadeIn );
		if( m_flHoldTime > 0.0f )
			SetNextThink( m_flFadeIn + m_flHoldTime );
	}
	else
	{
		ClearBits( pev->spawnflags, SF_FOG_ACTIVE );
		Send( NULL, m_flFadeOut );
		DontThink();
	}
}

void CEnvFog::Think( void )
{
	Turn( false );
}

void CEnvFog::UpdateOnRemove( void )
{
	if( FBitSet( pev->spawnflags, SF_FOG_ACTIVE ) && !g_fGameOver )
		Turn( false );
	BaseClass::UpdateOnRemove();
}

void CEnvFog::SendInitialState( CBaseEntity *pPlayer )
{
	if( FBitSet( pev->spawnflags, SF_FOG_ACTIVE ))
		Send( pPlayer, 0.0f );
}

void CEnvFog::Send( CBaseEntity *pPlayer, float fadeTime )
{
	int flags = 0;
	if( FBitSet( pev->spawnflags, SF_FOG_ACTIVE )) flags |= FOG_FL_ACTIVE;
	if( FBitSet( pev->spawnflags, SF_FOG_SKY )) flags |= FOG_FL_SKY;

	MESSAGE_BEGIN( pPlayer ? MSG_ONE : MSG_ALL, gmsgFog, NULL, pPlayer ? pPlayer->edict() : NULL );
		WRITE_BYTE( flags );
		WRITE_BYTE( pev->rendercolor.x );
		WRITE_BYTE( pev->rendercolor.y );
		WRITE_BYTE( pev->rendercolor.z );
		WRITE_LONG( Q_min( Density(), 1.0f ) * FOG_DENSITY_UNIT );
		WRITE_LONG( m_flStart );
		WRITE_LONG( m_flHeight );
		WRITE_LONG( fadeTime * 1000.0f );
	MESSAGE_END();
}
