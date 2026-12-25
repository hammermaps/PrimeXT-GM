/*
env_state.cpp - a state that can be switched and used as a master
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"

#define SF_ENVSTATE_START_ON	BIT( 0 )
#define SF_ENVSTATE_DEBUG	BIT( 1 )

class CEnvState : public CBaseDelay
{
	DECLARE_CLASS( CEnvState, CBaseDelay );
public:
	void Spawn( void ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	int ObjectCaps( void ) override { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	DECLARE_DATADESC();

private:
	void SwitchThink( void );
	void Switch( CBaseEntity *activator, bool on );

	float	m_turnOnTime = 0.0f;
	float	m_turnOffTime = 0.0f;
	string_t	m_onOn = 0;
	string_t	m_onOff = 0;
};

LINK_ENTITY_TO_CLASS( env_state, CEnvState );

BEGIN_DATADESC( CEnvState )
	DEFINE_KEYFIELD( m_turnOnTime, FIELD_FLOAT, "turnontime" ),
	DEFINE_KEYFIELD( m_turnOffTime, FIELD_FLOAT, "turnofftime" ),
	DEFINE_KEYFIELD( m_onOn, FIELD_STRING, "fire_when_on" ),
	DEFINE_KEYFIELD( m_onOff, FIELD_STRING, "fire_when_off" ),
	DEFINE_FUNCTION( SwitchThink ),
END_DATADESC()

void CEnvState::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "turnontime" ))
		m_turnOnTime = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "turnofftime" ))
		m_turnOffTime = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fire_when_on" ))
		m_onOn = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fire_when_off" ))
		m_onOff = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CEnvState::Spawn( void )
{
	m_iState = FBitSet( pev->spawnflags, SF_ENVSTATE_START_ON ) ? STATE_ON : STATE_OFF;

	// the names of the reference are sound fields of the engine
	if( !FStringNull( pev->noise1 ))
		m_onOn = pev->noise1;
	if( !FStringNull( pev->noise2 ))
		m_onOff = pev->noise2;
	pev->noise1 = pev->noise2 = NULL_STRING;
}

void CEnvState::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const bool debug = FBitSet( pev->spawnflags, SF_ENVSTATE_DEBUG );

	if( IsLockedByMaster( pActivator ))
	{
		if( debug )
			ALERT( at_console, "env_state \"%s\": locked by the master \"%s\"\n", GetTargetname(), STRING( m_sMaster ));
		return;
	}
	if( !ShouldToggle( useType ))
		return;

	const bool on = m_iState == STATE_OFF || m_iState == STATE_TURN_OFF;
	const float time = on ? m_turnOnTime : m_turnOffTime;

	if( time <= 0.0f )
	{
		Switch( pActivator, on );
		return;
	}

	m_iState = on ? STATE_TURN_ON : STATE_TURN_OFF;
	m_hActivator = pActivator;
	SetThink( &CEnvState::SwitchThink );
	SetNextThink( time );
	if( debug )
		ALERT( at_console, "env_state \"%s\": will be %s in %g seconds\n", GetTargetname(), on ? "on" : "off", time );
}

void CEnvState::SwitchThink( void )
{
	Switch( m_hActivator, m_iState == STATE_TURN_ON );
}

void CEnvState::Switch( CBaseEntity *activator, bool on )
{
	SetThink( NULL );
	DontThink();
	m_iState = on ? STATE_ON : STATE_OFF;
	if( FBitSet( pev->spawnflags, SF_ENVSTATE_DEBUG ))
		ALERT( at_console, "env_state \"%s\": is %s\n", GetTargetname(), on ? "on" : "off" );

	UTIL_FireTargets( pev->target, activator, this, on ? USE_ON : USE_OFF );
	UTIL_FireTargets( on ? m_onOn : m_onOff, activator, this, USE_TOGGLE );
}
