/*
trigger_condition.cpp - compares a key of an entity with a value
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "saverestore.h"
#include "value_operation.h"

#define SF_CONDITION_START_OFF	BIT( 0 )
#define SF_CONDITION_NO_X		BIT( 1 )	// the next bits are Y and Z
#define SF_CONDITION_CYCLIC		BIT( 5 )
#define SF_CONDITION_KEEP_ACTIVATOR	BIT( 6 )
#define SF_CONDITION_IGNORE_FIRST	BIT( 7 )
#define SF_CONDITION_CHECK_AT_ONCE	BIT( 9 )

class CTriggerCondition : public CPointEntity
{
	DECLARE_CLASS( CTriggerCondition, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Spawn( void ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	STATE GetState( void ) override { return GetState( m_hActivator ); }
	STATE GetState( CBaseEntity *pActivator ) override;

	DECLARE_DATADESC();

private:
	enum { REPEAT_NEVER = 0, REPEAT_TRUE, REPEAT_FALSE, REPEAT_ALWAYS };	// m_iCheckBehaviour

	void MonitorThink( void );
	void Evaluate( void );
	bool Compare( CBaseEntity *activator, bool &result );	// false if it is not possible
	float VectorNumber( Vector v ) const;
	float Number( const key_value_t &value ) const;
	static bool ReadVector( const key_value_t &value, Vector &result );

	EHANDLE	m_hActivator;
	BOOL	m_active = FALSE;
	BOOL	m_hasResult = FALSE;
	BOOL	m_lastResult = FALSE;

	string_t	m_key = 0;
	string_t	m_sourceEntity = 0;
	string_t	m_sourceKey = 0;
	string_t	m_checkValue = 0;
	int	m_test = 0;
	int	m_behavior = 0;
	float	m_interval = 0.0f;
};

LINK_ENTITY_TO_CLASS( trigger_condition, CTriggerCondition );

BEGIN_DATADESC( CTriggerCondition )
	DEFINE_KEYFIELD( m_key, FIELD_STRING, "m_iszValueName" ),
	DEFINE_KEYFIELD( m_sourceEntity, FIELD_STRING, "m_iszSourceName" ),
	DEFINE_KEYFIELD( m_sourceKey, FIELD_STRING, "m_iszSourceKey" ),
	DEFINE_KEYFIELD( m_checkValue, FIELD_STRING, "m_iszCheckValue" ),
	DEFINE_KEYFIELD( m_test, FIELD_INTEGER, "m_iCheckType" ),
	DEFINE_KEYFIELD( m_behavior, FIELD_INTEGER, "m_iCheckBehaviour" ),
	DEFINE_KEYFIELD( m_interval, FIELD_FLOAT, "m_fCheckInterval" ),
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),
	DEFINE_FIELD( m_active, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hasResult, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_lastResult, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( MonitorThink ),
END_DATADESC()

void CTriggerCondition::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "m_iszValueName" ))
		m_key = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszSourceName" ))
		m_sourceEntity = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszSourceKey" ))
		m_sourceKey = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszCheckValue" ))
		m_checkValue = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iCheckType" ))
		m_test = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iCheckBehaviour" ))
		m_behavior = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_fCheckInterval" ))
		m_interval = Q_atof( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerCondition::Spawn( void )
{
	BaseClass::Spawn();
	if( FStringNull( pev->target ) || FStringNull( m_key ))
		ALERT( at_error, "trigger_condition \"%s\" has no entity or no key to compare\n", GetTargetname( ));

	m_active = !FBitSet( pev->spawnflags, SF_CONDITION_START_OFF ) && !FBitSet( pev->spawnflags, SF_CONDITION_CYCLIC );
	if( m_active )
	{
		SetThink( &CTriggerCondition::MonitorThink );
		SetNextThink( 0.1f );	// the entities have to spawn first
	}
}

void CTriggerCondition::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	m_hActivator = pActivator;
	m_hasResult = FALSE;

	if( FBitSet( pev->spawnflags, SF_CONDITION_CYCLIC ))
	{
		Evaluate();
		return;
	}

	m_active = useType == USE_ON ? TRUE : useType == USE_OFF ? FALSE : !m_active;
	if( m_active )
	{
		SetThink( &CTriggerCondition::MonitorThink );
		SetNextThink( FBitSet( pev->spawnflags, SF_CONDITION_CHECK_AT_ONCE ) ? 0.0f : m_interval );
	}
	else
	{
		SetThink( NULL );
		DontThink();
	}
}

void CTriggerCondition::MonitorThink( void )
{
	// first the next time, because the target can switch this entity off
	SetNextThink( Q_max( m_interval, 0.0f ));
	Evaluate();
}

STATE CTriggerCondition::GetState( CBaseEntity *pActivator )
{
	bool result;
	return Compare( pActivator, result ) && result ? STATE_ON : STATE_OFF;
}

void CTriggerCondition::Evaluate( void )
{
	bool result;
	if( !Compare( m_hActivator, result ))
		return;

	bool fire = true;
	if( !FBitSet( pev->spawnflags, SF_CONDITION_CYCLIC ))
	{
		if( !m_hasResult )
			fire = !FBitSet( pev->spawnflags, SF_CONDITION_IGNORE_FIRST );
		else if( result == (bool)m_lastResult )
			fire = m_behavior == REPEAT_ALWAYS || m_behavior == ( result ? REPEAT_TRUE : REPEAT_FALSE );
	}

	m_hasResult = TRUE;
	m_lastResult = result;
	if( fire )
		UTIL_FireTargets( result ? pev->netname : pev->message, FBitSet( pev->spawnflags, SF_CONDITION_KEEP_ACTIVATOR ) ? (CBaseEntity *)m_hActivator : this, this, USE_TOGGLE );
}

// a single number of a vector if only one is used, its length otherwise
float CTriggerCondition::VectorNumber( Vector v ) const
{
	int used = 0, last = 0;
	for( int i = 0; i < 3; i++ )
	{
		if( FBitSet( pev->spawnflags, SF_CONDITION_NO_X << i ))
			v[i] = 0.0f;
		else
		{
			used++;
			last = i;
		}
	}
	return used == 1 ? v[last] : v.Length();
}

bool CTriggerCondition::ReadVector( const key_value_t &value, Vector &result )
{
	if( value.type == key_value_t::VECTOR )
		result = value.vector;
	return value.type == key_value_t::VECTOR ||
		( value.type == key_value_t::TEXT && sscanf( STRING( value.text ), "%f %f %f", &result.x, &result.y, &result.z ) == 3 );
}

float CTriggerCondition::Number( const key_value_t &value ) const
{
	Vector vector;

	if( ReadVector( value, vector ))
		return VectorNumber( vector );
	switch( value.type )
	{
	case key_value_t::INTEGER: return value.integer;
	case key_value_t::NUMBER: return value.number;
	case key_value_t::TEXT: return Q_atof( STRING( value.text ));
	default: return 0.0f;
	}
}

bool CTriggerCondition::Compare( CBaseEntity *activator, bool &result )
{
	if( FStringNull( pev->target ) || FStringNull( m_key ))
		return false;

	CBaseEntity *entity = UTIL_FindEntityByTargetname( NULL, GetTarget(), activator );
	key_value_t value, other;

	if( !entity || !UTIL_ReadKey( entity, STRING( m_key ), value ))
	{
		ALERT( at_aiconsole, "trigger_condition \"%s\": %s \"%s\"\n", GetTargetname(), entity ? "unknown key" : "no entity", entity ? STRING( m_key ) : GetTarget( ));
		return false;
	}

	if( !FStringNull( m_sourceEntity ) && !FStringNull( m_sourceKey ))
	{
		entity = UTIL_FindEntityByTargetname( NULL, STRING( m_sourceEntity ), activator );
		if( !entity || !UTIL_ReadKey( entity, STRING( m_sourceKey ), other ))
		{
			ALERT( at_aiconsole, "trigger_condition \"%s\": no key \"%s\" of \"%s\"\n", GetTargetname(), STRING( m_sourceKey ), STRING( m_sourceEntity ));
			return false;
		}
	}
	else
	{
		other.type = key_value_t::TEXT;
		other.text = m_checkValue;
	}

	// order of the key m_iCheckType
	static const int tests[] = { logic::TEST_EQUAL, logic::TEST_NOT_EQUAL, logic::TEST_LESS, logic::TEST_GREATER, logic::TEST_LESS_EQUAL, logic::TEST_GREATER_EQUAL };
	const bool bits = m_test == ARRAYSIZE( tests );
	const bool equality = m_test == 0 || m_test == 1;
	bool valid = bits || ( m_test >= 0 && m_test < ARRAYSIZE( tests ));
	const int test = valid && !bits ? tests[m_test] : 0;
	Vector vector;

	switch( value.type )
	{
	case key_value_t::INTEGER:
	{
		// not over float, which would change big numbers
		const int number = other.type == key_value_t::INTEGER ? other.integer : other.type == key_value_t::TEXT && !ReadVector( other, vector ) ?
			Q_atoi( STRING( other.text )) : logic::ToInteger( Number( other ));
		result = bits ? FBitSet( value.integer, number ) != 0 : logic::Compare( value.integer, number, test );
		break;
	}
	case key_value_t::NUMBER:
		valid = valid && !bits;
		result = logic::Compare( value.number, Number( other ), test );
		break;
	case key_value_t::VECTOR:
		valid = valid && !bits;
		if( equality && ReadVector( other, vector ))
		{
			result = m_test == 0;
			for( int i = 0; i < 3; i++ )
			{
				if( !FBitSet( pev->spawnflags, SF_CONDITION_NO_X << i ) && fabs( value.vector[i] - vector[i] ) > 0.01f )
					result = m_test == 1;
			}
		}
		else
			result = logic::Compare( VectorNumber( value.vector ), Number( other ), test );
		break;
	default:
	{
		valid = equality;
		char text[128];
		const char *second = STRING( other.text );
		if( other.type == key_value_t::INTEGER || other.type == key_value_t::NUMBER )
		{
			if( other.type == key_value_t::INTEGER )
				Q_snprintf( text, sizeof( text ), "%d", other.integer );
			else
				Q_snprintf( text, sizeof( text ), "%g", other.number );
			second = text;
		}
		else if( other.type == key_value_t::VECTOR )
		{
			Q_snprintf( text, sizeof( text ), "%g %g %g", other.vector.x, other.vector.y, other.vector.z );
			second = text;
		}
		result = FStrEq( STRING( value.text ), second ) == ( m_test == 0 );
		break;
	}
	}

	if( !valid )
		ALERT( at_error, "trigger_condition \"%s\": the key \"%s\" cannot be compared with test %d\n", GetTargetname(), STRING( m_key ), m_test );
	return valid;
}
