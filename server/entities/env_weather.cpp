/*
env_weather.cpp - rain and snow that can be turned on and off, everywhere or in a volume
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "env_weather.h"
#include "player.h"
#include "locus.h"
#include "user_messages.h"
#include "fx_flags.h"

extern DLL_GLOBAL BOOL g_fGameOver;

#define SF_WEATHER_ACTIVE		1
#define SF_WEATHER_LOCALIZED	8
#define SF_WEATHER_ROUND		16
#define SF_WEATHER_NO_SPLASHES	64
#define SF_WEATHER_NO_RIPPLES	128
#define SF_WEATHER_IGNORE_WATER	512

constexpr float MOVE_INTERVAL = 0.1f;
constexpr float SKY_HEIGHT = 16384.0f;

BEGIN_DATADESC( CBaseWeather )
	DEFINE_KEYFIELD( m_iIntensity, FIELD_INTEGER, "intensity" ),
	DEFINE_KEYFIELD( m_flUpdatePeriod, FIELD_FLOAT, "update_period" ),
	DEFINE_KEYFIELD( m_iDistance, FIELD_INTEGER, "distance" ),
	DEFINE_KEYFIELD( m_iMinHeight, FIELD_INTEGER, "min_height" ),
	DEFINE_KEYFIELD( m_iMaxHeight, FIELD_INTEGER, "max_height" ),
	DEFINE_KEYFIELD( m_iszPosition, FIELD_STRING, "position" ),
	DEFINE_FIELD( m_vecPlace, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_vecFlakeSize.x, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecFlakeSize.y, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecSpeed.x, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecSpeed.y, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecSplashColor, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecRippleColor, FIELD_VECTOR ),
	DEFINE_FIELD( m_flActivated, FIELD_TIME ),
END_DATADESC()

void CBaseWeather::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;

	if( FStrEq( pkvd->szKeyName, "intensity" ))
		m_iIntensity = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "update_period" ))
		m_flUpdatePeriod = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "distance" ))
		m_iDistance = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "min_height" ))
		m_iMinHeight = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "max_height" ))
		m_iMaxHeight = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "position" ))
		m_iszPosition = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "snowflake_min_size" ))
		m_vecFlakeSize.x = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "snowflake_max_size" ))
		m_vecFlakeSize.y = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "snowflake_min_speed" ) || FStrEq( pkvd->szKeyName, "raindrop_min_speed" ))
		m_vecSpeed.x = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "snowflake_max_speed" ) || FStrEq( pkvd->szKeyName, "raindrop_max_speed" ))
		m_vecSpeed.y = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "splash_rendercolor" ))
		UTIL_StringToVector( m_vecSplashColor, pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "ripple_rendercolor" ))
		UTIL_StringToVector( m_vecRippleColor, pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CBaseWeather::Spawn( void )
{
	if( !IsWeather( ))
		return;

	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	if( IsBrush( ))
		SET_MODEL( edict(), GetModel( ));	// for the size
	pev->effects |= EF_NODRAW;

	if( m_iIntensity <= 0 )
		m_iIntensity = 150;
	if( m_flUpdatePeriod <= 0.0f )
		m_flUpdatePeriod = IsSnow() ? 0.5f : 0.3f;
	if( m_iDistance <= 0 )
		m_iDistance = IsSnow() ? 300 : 400;
	if( m_iMinHeight <= 0 )
		m_iMinHeight = 100;
	if( m_iMaxHeight <= 0 )
		m_iMaxHeight = Q_max( 300, m_iMinHeight );

	if( FStringNull( pev->targetname ))
		SetBits( pev->spawnflags, SF_WEATHER_ACTIVE );
}

void CBaseWeather::Activate( void )
{
	if( IsWeather() && IsActive( ))
		Update();
}

bool CBaseWeather::IsActive( void ) const
{
	return FBitSet( pev->spawnflags, SF_WEATHER_ACTIVE ) != 0;
}

bool CBaseWeather::IsGlobal( void ) const
{
	return !IsBrush() && !FBitSet( pev->spawnflags, SF_WEATHER_LOCALIZED );
}

void CBaseWeather::GetState( weather_state_t &state ) const
{
	// the default values are a normal rain
	const float usual = IsSnow() ? 300.0f : 500.0f;
	state.snow = IsSnow();
	state.dripsPerSecond = bound( 1, (int)( m_iIntensity / m_flUpdatePeriod / usual * 600.0f ), 4000 );
	state.distance = m_iDistance;
	state.height = SKY_HEIGHT;
}

void CBaseWeather::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !IsWeather() || !ShouldToggle( useType, IsActive( )))
		return;

	pev->spawnflags ^= SF_WEATHER_ACTIVE;
	m_flActivated = gpGlobals->time;
	Update();
}

void CBaseWeather::Update( void )
{
	if( IsGlobal( ))
	{
		for( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)UTIL_PlayerByIndex( i );
			if( pPlayer )
				pPlayer->m_bRainNeedsUpdate = true;
		}
		return;
	}

	if( IsActive( ))
	{
		GetPlace( m_vecPlace );
		SetNextThink( MOVE_INTERVAL );
	}
	else DontThink();
	SendVolume( NULL, false );
}

void CBaseWeather::Think( void )
{
	Vector place;

	SetNextThink( MOVE_INTERVAL );
	if( GetPlace( place ) && place != m_vecPlace )
	{
		m_vecPlace = place;
		SendVolume( NULL, true );
	}
}

void CBaseWeather::UpdateOnRemove( void )
{
	if( IsWeather() && IsActive( ))
	{
		ClearBits( pev->spawnflags, SF_WEATHER_ACTIVE );
		if( !g_fGameOver )
			Update();
	}
	BaseClass::UpdateOnRemove();
}

void CBaseWeather::SendInitialState( CBaseEntity *pPlayer )
{
	if( IsWeather() && IsActive() && !IsGlobal( ))
		SendVolume( pPlayer, false );
}

bool CBaseWeather::GetPlace( Vector &origin )
{
	origin = IsBrush() ? Center() : GetAbsOrigin();
	return FStringNull( m_iszPosition ) || TryCalcLocus_Position( this, this, STRING( m_iszPosition ), origin );
}

void CBaseWeather::SendVolume( CBaseEntity *pPlayer, bool moved )
{
	int flags = 0;
	if( IsActive( )) flags |= PRECIP_VOL_ACTIVE;
	if( IsSnow( )) flags |= PRECIP_VOL_SNOW;
	if( !IsBrush() && FBitSet( pev->spawnflags, SF_WEATHER_ROUND )) flags |= PRECIP_VOL_ROUND;
	if( IsSnow() || FBitSet( pev->spawnflags, SF_WEATHER_NO_SPLASHES )) flags |= PRECIP_VOL_NO_SPLASHES;
	if( moved ) flags |= PRECIP_VOL_MOVED;

	Vector center = m_vecPlace;
	Vector size = pev->size;
	bool water = false;
	if( !IsBrush( ))
	{
		// from the place where they begin down to the ground
		TraceResult tr;
		UTIL_TraceLine( m_vecPlace, m_vecPlace - Vector( 0.0f, 0.0f, 4096.0f ), ignore_monsters, edict(), &tr );
		float ground = tr.vecEndPos.z;
		water = !FBitSet( pev->spawnflags, SF_WEATHER_IGNORE_WATER )
			&& UTIL_PointContents( tr.vecEndPos + Vector( 0.0f, 0.0f, 1.0f )) == CONTENTS_WATER;
		if( water )
			// it is exact to one unit only and the rings must not be below the surface
			ground = UTIL_WaterLevel( tr.vecEndPos, ground, m_vecPlace.z ) + 1.0f;

		const float top = m_vecPlace.z + ( m_iMinHeight + m_iMaxHeight ) * 0.5f;
		center.z = ( top + ground ) * 0.5f;
		size = Vector( m_iDistance * 2.0f, m_iDistance * 2.0f, top - ground );
	}

	if( water && FBitSet( pev->spawnflags, SF_WEATHER_NO_RIPPLES ))
		SetBits( flags, PRECIP_VOL_NO_SPLASHES );

	// sizes and speeds compared to the defaults of featureful
	const auto Scale = []( const Vector2D &range, float usual )
	{
		const float low = range.x > 0.0f ? range.x : range.y;
		const float high = range.y > 0.0f ? range.y : range.x;
		return low > 0.0f ? bound( 0.1f, ( low + high ) * 0.5f / usual, 12.0f ) : 1.0f;
	};
	Vector splash = water ? m_vecRippleColor : m_vecSplashColor;
	if( splash == g_vecZero )
		splash = pev->rendercolor;

	MESSAGE_BEGIN( pPlayer ? MSG_ONE : MSG_ALL, gmsgWeatherVolume, NULL, pPlayer ? pPlayer->edict() : NULL );
		WRITE_SHORT( entindex( ));
		WRITE_BYTE( flags );
		if( FBitSet( flags, PRECIP_VOL_ACTIVE ))
		{
			WRITE_COORD( center.x );
			WRITE_COORD( center.y );
			WRITE_COORD( center.z );
			WRITE_COORD( size.x );
			WRITE_COORD( size.y );
			WRITE_COORD( size.z );
			if( !moved )
			{
				WRITE_SHORT( bound( 1, (int)( m_iIntensity / m_flUpdatePeriod ), 32767 ));
				WRITE_BYTE( pev->rendercolor.x );
				WRITE_BYTE( pev->rendercolor.y );
				WRITE_BYTE( pev->rendercolor.z );
				WRITE_BYTE( bound( 0, (int)pev->renderamt, 255 ));
				WRITE_BYTE( splash.x );
				WRITE_BYTE( splash.y );
				WRITE_BYTE( splash.z );
				WRITE_SHORT( (int)( Scale( m_vecFlakeSize, 2.25f ) * 100.0f ));
				WRITE_SHORT( (int)( Scale( m_vecSpeed, IsSnow() ? 150.0f : 1150.0f ) * 100.0f ));
			}
		}
	MESSAGE_END();
}

bool Weather_GetGlobal( weather_state_t &state )
{
	CBaseWeather *pNewest = NULL;
	bool found = false;

	for( const char *name : { "env_rain", "env_snow" } )
	{
		CBaseEntity *pEntity = NULL;
		while(( pEntity = UTIL_FindEntityByClassname( pEntity, name )) != NULL )
		{
			CBaseWeather *pWeather = (CBaseWeather *)pEntity;
			if( !pWeather->IsWeather() || !pWeather->IsGlobal( ))
				continue;
			found = true;
			if( pWeather->IsActive() && ( !pNewest || pWeather->ActivatedAfter( pNewest )))
				pNewest = pWeather;
		}
	}

	memset( &state, 0, sizeof( state ));
	if( pNewest )
		pNewest->GetState( state );
	return found;
}

class CEnvSnow : public CBaseWeather
{
public:
	bool IsSnow( void ) const override { return true; }
};

class CFuncRainVolume : public CBaseWeather
{
public:
	bool IsBrush( void ) const override { return true; }
};

class CFuncSnowVolume : public CEnvSnow
{
public:
	bool IsBrush( void ) const override { return true; }
};

LINK_ENTITY_TO_CLASS( env_snow, CEnvSnow );
LINK_ENTITY_TO_CLASS( func_rainvolume, CFuncRainVolume );
LINK_ENTITY_TO_CLASS( func_snowvolume, CFuncSnowVolume );
