/*
calc_state.cpp - combines the states of two entities
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"

#define SF_CALCSTATE_DEBUG	BIT( 1 )

class CCalcState : public CPointEntity
{
	DECLARE_CLASS( CCalcState, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	STATE GetState( void ) override { return GetState( NULL ); }
	STATE GetState( CBaseEntity *pActivator ) override;

	DECLARE_DATADESC();

private:
	enum { LOGIC_AND = 0, LOGIC_OR, LOGIC_NAND, LOGIC_NOR, LOGIC_XOR, LOGIC_XNOR };
	enum { FALLBACK_ERROR = 0, FALLBACK_OFF, FALLBACK_ON };

	bool GetOperand( CBaseEntity *activator, string_t name, int fallback, bool &on );
	bool Calculate( CBaseEntity *activator, bool &result );

	string_t	m_left = 0;
	string_t	m_right = 0;
	int	m_operation = 0;
	int	m_leftFallback = 0;
	int	m_rightFallback = 0;
	string_t	m_onFalse = 0;
	string_t	m_onTrue = 0;
};

LINK_ENTITY_TO_CLASS( calc_state, CCalcState );

BEGIN_DATADESC( CCalcState )
	DEFINE_KEYFIELD( m_left, FIELD_STRING, "left_operand" ),
	DEFINE_KEYFIELD( m_right, FIELD_STRING, "right_operand" ),
	DEFINE_KEYFIELD( m_operation, FIELD_INTEGER, "operation" ),
	DEFINE_KEYFIELD( m_leftFallback, FIELD_INTEGER, "left_fallback" ),
	DEFINE_KEYFIELD( m_rightFallback, FIELD_INTEGER, "right_fallback" ),
	DEFINE_KEYFIELD( m_onFalse, FIELD_STRING, "fire_when_false" ),
	DEFINE_KEYFIELD( m_onTrue, FIELD_STRING, "fire_when_true" ),
END_DATADESC()

void CCalcState::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "left_operand" ))
		m_left = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "right_operand" ))
		m_right = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "operation" ))
		m_operation = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "left_fallback" ))
		m_leftFallback = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "right_fallback" ))
		m_rightFallback = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fire_when_false" ))
		m_onFalse = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fire_when_true" ))
		m_onTrue = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

bool CCalcState::GetOperand( CBaseEntity *activator, string_t name, int fallback, bool &on )
{
	CBaseEntity *entity = FStringNull( name ) ? NULL : UTIL_FindEntityByTargetname( NULL, STRING( name ), activator );

	if( entity )
		on = entity->GetState( activator ) == STATE_ON;
	else if( fallback == FALLBACK_OFF || fallback == FALLBACK_ON )
		on = fallback == FALLBACK_ON;
	else
	{
		ALERT( at_error, "calc_state \"%s\": there is no entity \"%s\"\n", GetTargetname(), STRING( name ));
		return false;
	}
	return true;
}

bool CCalcState::Calculate( CBaseEntity *activator, bool &result )
{
	static int depth = 0;
	bool left, right;

	if( depth >= 32 )
	{
		ALERT( at_error, "calc_state \"%s\": the entities ask each other in a circle\n", GetTargetname( ));
		return false;
	}

	depth++;
	const bool success = GetOperand( activator, m_left, m_leftFallback, left ) && GetOperand( activator, m_right, m_rightFallback, right );
	depth--;
	if( !success )
		return false;

	switch( m_operation )
	{
	case LOGIC_AND: result = left && right; break;
	case LOGIC_OR: result = left || right; break;
	case LOGIC_NAND: result = !( left && right ); break;
	case LOGIC_NOR: result = !( left || right ); break;
	case LOGIC_XOR: result = left != right; break;
	case LOGIC_XNOR: result = left == right; break;
	default:
		ALERT( at_error, "calc_state \"%s\": unknown operation %d\n", GetTargetname(), m_operation );
		return false;
	}

	if( FBitSet( pev->spawnflags, SF_CALCSTATE_DEBUG ))
		ALERT( at_console, "calc_state \"%s\": %s is %s, %s is %s, the result is %s\n", GetTargetname(), STRING( m_left ), left ? "on" : "off",
			STRING( m_right ), right ? "on" : "off", result ? "on" : "off" );
	return true;
}

STATE CCalcState::GetState( CBaseEntity *pActivator )
{
	bool result;
	return Calculate( pActivator, result ) && result ? STATE_ON : STATE_OFF;
}

void CCalcState::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	bool result;
	if( !Calculate( pActivator, result ))
		return;
	UTIL_FireTargets( pev->target, pActivator, this, result ? USE_ON : USE_OFF );
	UTIL_FireTargets( result ? m_onTrue : m_onFalse, pActivator, this, USE_TOGGLE );
}
