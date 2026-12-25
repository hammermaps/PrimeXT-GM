/*
env_weather.h - rain and snow that can be turned on and off, everywhere or in a volume
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"

struct weather_state_t
{
	bool	snow;
	int		dripsPerSecond;
	float	distance;
	float	height;		// nothing falls above it
};

// false if the map does not have such an entity, env_rainmodify decides then
bool Weather_GetGlobal( weather_state_t &state );

class CBaseWeather : public CPointEntity
{
	DECLARE_CLASS( CBaseWeather, CPointEntity );
public:
	void Spawn( void );
	void Activate( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void Think( void );
	void UpdateOnRemove( void );
	void SendInitialState( CBaseEntity *pPlayer );
	STATE GetState( void ) { return IsActive() ? STATE_ON : STATE_OFF; }

	virtual bool IsSnow( void ) const { return false; }
	virtual bool IsWeather( void ) { return true; }	// false for the old kind of env_rain
	virtual bool IsBrush( void ) const { return false; }
	bool IsActive( void ) const;
	bool IsGlobal( void ) const;
	void GetState( weather_state_t &state ) const;
	bool ActivatedAfter( const CBaseWeather *pOther ) const { return m_flActivated > pOther->m_flActivated; }

	DECLARE_DATADESC();

protected:
	int		m_iIntensity;		// drops for each period

private:
	bool GetPlace( Vector &origin );
	void SendVolume( CBaseEntity *pPlayer, bool moved );
	void Update( void );

	float	m_flUpdatePeriod;
	int		m_iDistance;		// from the center to the sides
	int		m_iMinHeight, m_iMaxHeight;	// where they begin, above the entity
	string_t	m_iszPosition;		// map value, see locus.h
	// of featureful, only for rain and snow at a place
	Vector2D	m_vecFlakeSize, m_vecSpeed;	// lowest and highest, 0 = as usual
	Vector		m_vecSplashColor, m_vecRippleColor;	// ripples are the splashes on water
	Vector	m_vecPlace;
	float	m_flActivated;	// the newest one counts
};
