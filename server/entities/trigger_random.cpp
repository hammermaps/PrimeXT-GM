/*
trigger_random.cpp - activates one of its targets by chance
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "value_operation.h"

#define SF_RANDOM_START_ON		BIT( 0 )
#define SF_RANDOM_ONCE		BIT( 1 )
#define SF_RANDOM_REUSABLE		BIT( 2 )
#define SF_RANDOM_TIMED		BIT( 3 )
#define SF_RANDOM_UNIQUE		BIT( 4 )
#define SF_RANDOM_NO_REPEAT		BIT( 5 )
#define SF_RANDOM_SCHEDULED		BIT( 6 )
#define SF_RANDOM_SCHEDULED_DELAY	BIT( 7 )

#define MAX_RANDOM_TARGETS		16

class CTriggerRandom : public CPointEntity
{
	DECLARE_CLASS( CTriggerRandom, CPointEntity );
public:
	void Spawn( void ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	STATE GetState( void ) override { return m_active ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	void TimedThink( void );
	void SetActive( bool active );
	float GetDelay( void );
	string_t Choose( void );
	bool FireRandom( CBaseEntity *activator );	// false if all targets have been used

	string_t	m_targets[MAX_RANDOM_TARGETS] = {};
	int	m_targetCount = 0;
	int	m_targetsLeft = 0;
	int	m_firstTarget = 0;
	string_t	m_lastTarget = 0;
	float	m_minDelay = 0.0f;
	float	m_maxDelay = 0.0f;
	int	m_limit = 0;
	int	m_counter = 0;
	int	m_seed = 0;
	int	m_delaySeed = 0;
	BOOL	m_active = FALSE;
	string_t	m_onLimit = 0;
	string_t	m_onExhaust = 0;
};

LINK_ENTITY_TO_CLASS( trigger_random, CTriggerRandom );
LINK_ENTITY_TO_CLASS( trigger_random_time, CTriggerRandom );	// Sven Co-op
LINK_ENTITY_TO_CLASS( trigger_random_unique, CTriggerRandom );

BEGIN_DATADESC( CTriggerRandom )
	DEFINE_AUTO_ARRAY( m_targets, FIELD_STRING ),
	DEFINE_KEYFIELD( m_targetCount, FIELD_INTEGER, "target_count" ),
	DEFINE_FIELD( m_targetsLeft, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_firstTarget, FIELD_INTEGER, "first_target" ),
	DEFINE_FIELD( m_lastTarget, FIELD_STRING ),
	DEFINE_KEYFIELD( m_minDelay, FIELD_FLOAT, "min_delay" ),
	DEFINE_KEYFIELD( m_maxDelay, FIELD_FLOAT, "max_delay" ),
	DEFINE_KEYFIELD( m_limit, FIELD_INTEGER, "trigger_number" ),
	DEFINE_FIELD( m_counter, FIELD_INTEGER ),
	DEFINE_FIELD( m_seed, FIELD_INTEGER ),
	DEFINE_FIELD( m_delaySeed, FIELD_INTEGER ),
	DEFINE_FIELD( m_active, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_onLimit, FIELD_STRING, "trigger_on_limit" ),
	DEFINE_KEYFIELD( m_onExhaust, FIELD_STRING, "trigger_on_exhaust" ),
	DEFINE_FUNCTION( TimedThink ),
END_DATADESC()

void CTriggerRandom::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "min_delay" ))
		m_minDelay = Q_max( Q_atof( pkvd->szValue ), 0.0f );
	else if( FStrEq( pkvd->szKeyName, "max_delay" ))
		m_maxDelay = Q_max( Q_atof( pkvd->szValue ), 0.0f );
	else if( FStrEq( pkvd->szKeyName, "trigger_number" ))
		m_limit = Q_max( Q_atoi( pkvd->szValue ), 0 );
	else if( FStrEq( pkvd->szKeyName, "target_count" ))
		m_targetCount = bound( 0, Q_atoi( pkvd->szValue ), MAX_RANDOM_TARGETS );
	else if( FStrEq( pkvd->szKeyName, "first_target" ))
		m_firstTarget = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trigger_on_limit" ))
		m_onLimit = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trigger_on_exhaust" ))
		m_onExhaust = ALLOC_STRING( pkvd->szValue );
	else if( !Q_strncmp( pkvd->szKeyName, "target", 6 ) && isdigit( (byte)pkvd->szKeyName[6] ))
	{
		const int number = Q_atoi( pkvd->szKeyName + 6 );
		if( number >= 1 && number <= MAX_RANDOM_TARGETS )
			m_targets[number - 1] = ALLOC_STRING( pkvd->szValue );
		else
			ALERT( at_error, "%s \"%s\": the key %s is not between 1 and %d\n", GetClassname(), GetTargetname(), pkvd->szKeyName, MAX_RANDOM_TARGETS );
	}
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerRandom::Spawn( void )
{
	BaseClass::Spawn();

	if( FClassnameIs( pev, "trigger_random_time" ))
		SetBits( pev->spawnflags, SF_RANDOM_TIMED );
	else if( FClassnameIs( pev, "trigger_random_unique" ))
	{
		SetBits( pev->spawnflags, SF_RANDOM_UNIQUE );
		if( FBitSet( pev->spawnflags, BIT( 0 )))
			SetBits( pev->spawnflags, SF_RANDOM_REUSABLE );
		ClearBits( pev->spawnflags, BIT( 0 ));
	}

	// empty targets up to the last one count, nothing happens if they are chosen
	for( int i = MAX_RANDOM_TARGETS; !m_targetCount && i > 0; i-- )
	{
		if( !FStringNull( m_targets[i - 1] ))
			m_targetCount = i;
	}

	m_targetsLeft = m_targetCount;
	m_seed = RANDOM_LONG( 0, 32767 );
	m_delaySeed = RANDOM_LONG( 0, 32767 );

	if( FBitSet( pev->spawnflags, SF_RANDOM_TIMED ) && FBitSet( pev->spawnflags, SF_RANDOM_START_ON ))
	{
		SetActive( true );
		pev->nextthink += 0.1f;	// the targets have to spawn first
	}
}

float CTriggerRandom::GetDelay( void )
{
	const float max = Q_max( m_minDelay, m_maxDelay );
	return FBitSet( pev->spawnflags, SF_RANDOM_SCHEDULED_DELAY ) ? logic::ScheduledRandom( m_delaySeed, m_minDelay, max ) : RANDOM_FLOAT( m_minDelay, max );
}

void CTriggerRandom::SetActive( bool active )
{
	if( active == (bool)m_active )
		return;

	m_active = active;
	m_counter = 0;
	if( active )
	{
		SetThink( &CTriggerRandom::TimedThink );
		SetNextThink( GetDelay( ));
	}
	else
	{
		SetThink( NULL );
		DontThink();
	}
}

string_t CTriggerRandom::Choose( void )
{
	const bool unique = FBitSet( pev->spawnflags, SF_RANDOM_UNIQUE );
	const int count = unique ? m_targetsLeft : m_targetCount;
	int index;

	if( count <= 0 )
		return NULL_STRING;

	if( m_firstTarget > 0 && m_firstTarget <= count )
		index = m_firstTarget - 1;
	else if( FBitSet( pev->spawnflags, SF_RANDOM_SCHEDULED ))
		index = logic::ScheduledRandom( m_seed, 0, count - 1 );
	else
		index = RANDOM_LONG( 0, count - 1 );
	m_firstTarget = 0;

	if( FBitSet( pev->spawnflags, SF_RANDOM_NO_REPEAT ) && m_targets[index] == m_lastTarget )
		index = ( index + 1 ) % count;

	const string_t target = m_lastTarget = m_targets[index];
	if( unique )
	{
		// used targets are behind the others
		m_targetsLeft--;
		m_targets[index] = m_targets[m_targetsLeft];
		m_targets[m_targetsLeft] = target;
	}
	return target;
}

bool CTriggerRandom::FireRandom( CBaseEntity *activator )
{
	const bool unique = FBitSet( pev->spawnflags, SF_RANDOM_UNIQUE );
	const bool wasLeft = m_targetsLeft > 0;
	const string_t target = Choose();
	const bool exhausted = unique && wasLeft && m_targetsLeft <= 0;

	if( exhausted && FBitSet( pev->spawnflags, SF_RANDOM_REUSABLE ))
		m_targetsLeft = m_targetCount;
	const bool more = !unique || m_targetsLeft > 0;

	UTIL_FireTargets( target, activator, this, USE_TOGGLE );
	if( exhausted )
		UTIL_FireTargets( m_onExhaust, activator, this, USE_TOGGLE );
	return more;
}

void CTriggerRandom::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( FBitSet( pev->spawnflags, SF_RANDOM_TIMED ))
		SetActive( useType == USE_ON ? true : useType == USE_OFF ? false : !m_active );
	else
		FireRandom( pActivator );
}

void CTriggerRandom::TimedThink( void )
{
	// first the next time, because the target can switch this entity off
	SetNextThink( GetDelay( ));
	const bool limit = m_limit > 0 && ++m_counter >= m_limit;
	if( limit || FBitSet( pev->spawnflags, SF_RANDOM_ONCE ))
		SetActive( false );

	if( !FireRandom( this ))
		SetActive( false );
	if( limit )
		UTIL_FireTargets( m_onLimit, this, this, USE_TOGGLE );
}
