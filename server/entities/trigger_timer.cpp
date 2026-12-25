/*
trigger_timer.cpp - activates its target again and again
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "value_operation.h"

#define SF_TIMER_START_ON		BIT( 0 )
#define SF_TIMER_NO_FIRST_DELAY	BIT( 5 )
#define SF_TIMER_FORWARD_ACTIVATOR	BIT( 6 )
#define SF_TIMER_SCHEDULED		BIT( 7 )
#define SF_TIMER_KEEP_COUNTER		BIT( 8 )

class CTriggerTimer : public CPointEntity
{
	DECLARE_CLASS( CTriggerTimer, CPointEntity );
public:
	void Spawn( void ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	STATE GetState( void ) override { return m_active ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	void TimerThink( void );
	void SetActive( bool active, CBaseEntity *activator );
	float GetDelay( void );

	float	m_minDelay = 0.0f;
	float	m_maxDelay = 0.0f;
	int	m_limit = 0;
	int	m_counter = 0;
	int	m_seed = 0;
	BOOL	m_active = FALSE;
	string_t	m_onLimit = 0;
	EHANDLE	m_hActivator;
};

LINK_ENTITY_TO_CLASS( trigger_timer, CTriggerTimer );

BEGIN_DATADESC( CTriggerTimer )
	DEFINE_KEYFIELD( m_minDelay, FIELD_FLOAT, "min_delay" ),
	DEFINE_KEYFIELD( m_maxDelay, FIELD_FLOAT, "max_delay" ),
	DEFINE_KEYFIELD( m_limit, FIELD_INTEGER, "trigger_number" ),
	DEFINE_KEYFIELD( m_onLimit, FIELD_STRING, "trigger_on_limit" ),
	DEFINE_FIELD( m_counter, FIELD_INTEGER ),
	DEFINE_FIELD( m_seed, FIELD_INTEGER ),
	DEFINE_FIELD( m_active, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),
	DEFINE_FUNCTION( TimerThink ),
END_DATADESC()

void CTriggerTimer::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "min_delay" ))
		m_minDelay = Q_max( Q_atof( pkvd->szValue ), 0.0f );
	else if( FStrEq( pkvd->szKeyName, "max_delay" ))
		m_maxDelay = Q_max( Q_atof( pkvd->szValue ), 0.0f );
	else if( FStrEq( pkvd->szKeyName, "trigger_number" ))
		m_limit = Q_max( Q_atoi( pkvd->szValue ), 0 );
	else if( FStrEq( pkvd->szKeyName, "trigger_on_limit" ))
		m_onLimit = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerTimer::Spawn( void )
{
	BaseClass::Spawn();
	m_seed = RANDOM_LONG( 0, 32767 );

	if( FBitSet( pev->spawnflags, SF_TIMER_START_ON ))
	{
		SetActive( true, NULL );
		pev->nextthink += 0.1f;	// the targets have to spawn first
	}
}

float CTriggerTimer::GetDelay( void )
{
	const float max = Q_max( m_minDelay, m_maxDelay );
	return FBitSet( pev->spawnflags, SF_TIMER_SCHEDULED ) ? logic::ScheduledRandom( m_seed, m_minDelay, max ) : RANDOM_FLOAT( m_minDelay, max );
}

void CTriggerTimer::SetActive( bool active, CBaseEntity *activator )
{
	if( active == (bool)m_active )
		return;

	m_active = active;
	m_hActivator = activator;

	if( active )
	{
		SetThink( &CTriggerTimer::TimerThink );
		SetNextThink( FBitSet( pev->spawnflags, SF_TIMER_NO_FIRST_DELAY ) ? 0.0f : GetDelay( ));
		return;
	}

	SetThink( NULL );
	DontThink();
	if( !FBitSet( pev->spawnflags, SF_TIMER_KEEP_COUNTER ))
		m_counter = 0;
}

void CTriggerTimer::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	SetActive( useType == USE_ON ? true : useType == USE_OFF ? false : !m_active, pActivator );
}

void CTriggerTimer::TimerThink( void )
{
	CBaseEntity *activator = this;
	if( FBitSet( pev->spawnflags, SF_TIMER_FORWARD_ACTIVATOR ))
		activator = m_hActivator;

	// first the next time, because the target can switch the timer off
	SetNextThink( GetDelay( ));
	const bool last = m_limit > 0 && ++m_counter >= m_limit;
	if( last )
	{
		SetActive( false, NULL );
		m_counter = 0;
	}

	UTIL_FireTargets( pev->target, activator, this, USE_TOGGLE );
	if( last )
		UTIL_FireTargets( m_onLimit, activator, this, USE_TOGGLE );
}
