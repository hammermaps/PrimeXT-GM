/*
env_clouds.cpp - clouds that drift over the sky, see client/render/gl_sky_clouds.cpp
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "user_messages.h"

extern DLL_GLOBAL BOOL g_fGameOver;

#define SF_CLOUDS_ACTIVE	1

// The newest entity that is on decides. Without one the clouds follow the weather.
class CEnvClouds : public CPointEntity
{
	DECLARE_CLASS( CEnvClouds, CPointEntity );
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void UpdateOnRemove( void );
	void SendInitialState( CBaseEntity *pPlayer );
	STATE GetState( void ) { return IsActive() ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	bool IsActive( void ) const { return FBitSet( pev->spawnflags, SF_CLOUDS_ACTIVE ) != 0; }
	static void Send( CBaseEntity *pPlayer, float fadeTime );

	float	m_flCoverage = 0.5f, m_flDarkness = 0.5f, m_flOvercast = 0.0f, m_flBrightness = 1.0f;
	float	m_flSpeed = 1.0f, m_flScale = 1.0f, m_flHorizon = 3.0f;
	float	m_flLightning = 0.0f;
	float	m_flFadeTime = 10.0f;
	float	m_flActivated = 0.0f;
	string_t	m_iszTexture;
};

LINK_ENTITY_TO_CLASS( env_clouds, CEnvClouds );

BEGIN_DATADESC( CEnvClouds )
	DEFINE_KEYFIELD( m_flCoverage, FIELD_FLOAT, "coverage" ),
	DEFINE_KEYFIELD( m_flDarkness, FIELD_FLOAT, "darkness" ),
	DEFINE_KEYFIELD( m_flOvercast, FIELD_FLOAT, "overcast" ),
	DEFINE_KEYFIELD( m_flBrightness, FIELD_FLOAT, "brightness" ),
	DEFINE_KEYFIELD( m_flSpeed, FIELD_FLOAT, "windspeed" ),
	DEFINE_KEYFIELD( m_flScale, FIELD_FLOAT, "cloudscale" ),
	DEFINE_KEYFIELD( m_flHorizon, FIELD_FLOAT, "horizon" ),
	DEFINE_KEYFIELD( m_flLightning, FIELD_FLOAT, "lightning" ),
	DEFINE_KEYFIELD( m_flFadeTime, FIELD_FLOAT, "fadetime" ),
	DEFINE_KEYFIELD( m_iszTexture, FIELD_STRING, "texture" ),
	DEFINE_FIELD( m_flActivated, FIELD_TIME ),
END_DATADESC()

void CEnvClouds::KeyValue( KeyValueData *pkvd )
{
	const float value = Q_atof( pkvd->szValue );
	pkvd->fHandled = TRUE;

	if( FStrEq( pkvd->szKeyName, "coverage" ))
		m_flCoverage = bound( 0.0f, value, 1.0f );
	else if( FStrEq( pkvd->szKeyName, "darkness" ))
		m_flDarkness = bound( 0.0f, value, 1.0f );
	else if( FStrEq( pkvd->szKeyName, "overcast" ))
		m_flOvercast = bound( 0.0f, value, 1.0f );
	else if( FStrEq( pkvd->szKeyName, "brightness" ))
		m_flBrightness = bound( 0.0f, value, 3.0f );
	else if( FStrEq( pkvd->szKeyName, "windspeed" ))
		m_flSpeed = bound( 0.0f, value, 20.0f );
	else if( FStrEq( pkvd->szKeyName, "cloudscale" ))
		m_flScale = value > 0.0f ? bound( 0.1f, value, 10.0f ) : 1.0f;
	else if( FStrEq( pkvd->szKeyName, "horizon" ))
		m_flHorizon = bound( 0.0f, value, 60.0f );
	else if( FStrEq( pkvd->szKeyName, "lightning" ))
		m_flLightning = bound( 0.0f, value, 60.0f );
	else if( FStrEq( pkvd->szKeyName, "fadetime" ))
		m_flFadeTime = Q_max( value, 0.0f );
	else if( FStrEq( pkvd->szKeyName, "texture" ))
		m_iszTexture = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CEnvClouds::Spawn( void )
{
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;

	if( FStringNull( pev->targetname ))
		SetBits( pev->spawnflags, SF_CLOUDS_ACTIVE );
}

void CEnvClouds::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !ShouldToggle( useType, IsActive( )))
		return;

	pev->spawnflags ^= SF_CLOUDS_ACTIVE;
	m_flActivated = gpGlobals->time;
	Send( NULL, m_flFadeTime );
}

void CEnvClouds::UpdateOnRemove( void )
{
	if( IsActive() && !g_fGameOver )
	{
		ClearBits( pev->spawnflags, SF_CLOUDS_ACTIVE );
		Send( NULL, m_flFadeTime );
	}
	BaseClass::UpdateOnRemove();
}

void CEnvClouds::SendInitialState( CBaseEntity *pPlayer )
{
	if( IsActive( ))
		Send( pPlayer, 0.0f );
}

void CEnvClouds::Send( CBaseEntity *pPlayer, float fadeTime )
{
	CEnvClouds *pNewest = NULL;
	CBaseEntity *pEntity = NULL;
	while(( pEntity = UTIL_FindEntityByClassname( pEntity, "env_clouds" )) != NULL )
	{
		CEnvClouds *pClouds = (CEnvClouds *)pEntity;
		if( pClouds->IsActive() && ( !pNewest || pClouds->m_flActivated > pNewest->m_flActivated ))
			pNewest = pClouds;
	}

	MESSAGE_BEGIN( pPlayer ? MSG_ONE : MSG_ALL, gmsgSkyClouds, NULL, pPlayer ? pPlayer->edict() : NULL );
		WRITE_BYTE( pNewest != NULL );
		if( pNewest )
		{
			WRITE_BYTE( pNewest->m_flCoverage * 255.0f );
			WRITE_BYTE( pNewest->m_flDarkness * 255.0f );
			WRITE_BYTE( pNewest->m_flOvercast * 255.0f );
			WRITE_BYTE( pNewest->m_flBrightness * 85.0f );
			WRITE_SHORT( pNewest->m_flSpeed * 100.0f );
			WRITE_SHORT( pNewest->pev->angles.y );
			WRITE_SHORT( pNewest->m_flScale * 100.0f );
			WRITE_BYTE( pNewest->m_flHorizon );
			WRITE_BYTE( pNewest->m_flLightning );
			// rendercolor 0 0 0 means white
			Vector color = pNewest->pev->rendercolor;
			if( color == g_vecZero )
				color = Vector( 255.0f, 255.0f, 255.0f );
			WRITE_BYTE( color.x );
			WRITE_BYTE( color.y );
			WRITE_BYTE( color.z );
			WRITE_STRING( STRING( pNewest->m_iszTexture ));
		}
		WRITE_SHORT( bound( 0.0f, fadeTime * 10.0f, 32767.0f ));
	MESSAGE_END();
}
