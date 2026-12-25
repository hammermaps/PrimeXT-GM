/*
trigger_compare.cpp - compares two numbers
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"
#include "value_operation.h"

class CTriggerCompare : public CPointEntity
{
	DECLARE_CLASS( CTriggerCompare, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	STATE GetState( void ) override { return GetState( NULL ); }
	STATE GetState( CBaseEntity *pActivator ) override;

	DECLARE_DATADESC();

private:
	bool GetValues( CBaseEntity *activator, float &a, float &b );

	string_t	m_value = 0;
	string_t	m_compareValue = 0;
	string_t	m_onPass = 0;
	string_t	m_onFail = 0;
	string_t	m_onEqual = 0;
	string_t	m_onNotEqual = 0;
	string_t	m_onLess = 0;
	string_t	m_onGreater = 0;
	string_t	m_onError = 0;
};

LINK_ENTITY_TO_CLASS( trigger_compare, CTriggerCompare );

BEGIN_DATADESC( CTriggerCompare )
	DEFINE_KEYFIELD( m_value, FIELD_STRING, "initial_value" ),
	DEFINE_KEYFIELD( m_compareValue, FIELD_STRING, "compare_value" ),
	DEFINE_KEYFIELD( m_onPass, FIELD_STRING, "pass_target" ),
	DEFINE_KEYFIELD( m_onFail, FIELD_STRING, "fail_target" ),
	DEFINE_KEYFIELD( m_onEqual, FIELD_STRING, "trigger_on_equal" ),
	DEFINE_KEYFIELD( m_onNotEqual, FIELD_STRING, "trigger_on_not_equal" ),
	DEFINE_KEYFIELD( m_onLess, FIELD_STRING, "trigger_on_less" ),
	DEFINE_KEYFIELD( m_onGreater, FIELD_STRING, "trigger_on_greater" ),
	DEFINE_KEYFIELD( m_onError, FIELD_STRING, "trigger_on_fail" ),
END_DATADESC()

void CTriggerCompare::KeyValue( KeyValueData *pkvd )
{
	const struct { const char *name; string_t &value; } keys[] =
	{
		{ "initial_value", m_value }, { "compare_value", m_compareValue }, { "pass_target", m_onPass }, { "fail_target", m_onFail },
		{ "trigger_on_equal", m_onEqual }, { "trigger_on_not_equal", m_onNotEqual }, { "trigger_on_less", m_onLess },
		{ "trigger_on_greater", m_onGreater }, { "trigger_on_fail", m_onError },
	};

	for( auto &key : keys )
	{
		if( FStrEq( pkvd->szKeyName, key.name ))
		{
			key.value = ALLOC_STRING( pkvd->szValue );
			pkvd->fHandled = TRUE;
			return;
		}
	}

	if( FStrEq( pkvd->szKeyName, "testtype" ))
	{
		pev->impulse = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else BaseClass::KeyValue( pkvd );
}

bool CTriggerCompare::GetValues( CBaseEntity *activator, float &a, float &b )
{
	a = b = 0.0f;	// empty keys
	return ( FStringNull( m_value ) || TryCalcLocus_Ratio( this, activator, STRING( m_value ), a ))
		&& ( FStringNull( m_compareValue ) || TryCalcLocus_Ratio( this, activator, STRING( m_compareValue ), b ));
}

STATE CTriggerCompare::GetState( CBaseEntity *pActivator )
{
	float a, b;
	return GetValues( pActivator, a, b ) && logic::Compare( a, b, pev->impulse ) ? STATE_ON : STATE_OFF;
}

void CTriggerCompare::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	float a, b;

	if( !GetValues( pActivator, a, b ))
	{
		UTIL_FireTargets( m_onError, pActivator, this, USE_TOGGLE );
		return;
	}

	UTIL_FireTargets( logic::Compare( a, b, pev->impulse ) ? m_onPass : m_onFail, pActivator, this, USE_TOGGLE );
	UTIL_FireTargets( a == b ? m_onEqual : m_onNotEqual, pActivator, this, USE_TOGGLE );
	if( a < b )
		UTIL_FireTargets( m_onLess, pActivator, this, USE_TOGGLE );
	else if( a > b )
		UTIL_FireTargets( m_onGreater, pActivator, this, USE_TOGGLE );
}
