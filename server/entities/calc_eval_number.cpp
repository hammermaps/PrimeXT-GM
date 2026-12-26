/*
calc_eval_number.cpp - calculates with two or three numbers
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CCalcEvalNumber : public CPointEntity
{
	DECLARE_CLASS( CCalcEvalNumber, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	bool CalcRatio( CBaseEntity *locus, float *result ) override;
	bool CalcPosition( CBaseEntity *locus, Vector *result ) override { return CalcVector( locus, *result ); }
	bool CalcVelocity( CBaseEntity *locus, Vector *result ) override { return CalcVector( locus, *result ); }
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	bool CalcVector( CBaseEntity *locus, Vector &result );

	string_t	m_operands[3] = {};
	int	m_operandCasts[3] = {};
	int	m_operation = 0;
	string_t	m_storeIn = 0;
	string_t	m_triggerOnFail = 0;
	string_t	m_min = 0;
	string_t	m_max = 0;
	int	m_clampPolicy = 0;
	int	m_vectorMode = 0;
	int	m_resultCast = 0;
};

LINK_ENTITY_TO_CLASS( calc_eval_number, CCalcEvalNumber );

BEGIN_DATADESC( CCalcEvalNumber )
	DEFINE_ARRAY( m_operands, FIELD_STRING, 3 ),
	DEFINE_ARRAY( m_operandCasts, FIELD_INTEGER, 3 ),
	DEFINE_KEYFIELD( m_operation, FIELD_INTEGER, "operation" ),
	DEFINE_KEYFIELD( m_storeIn, FIELD_STRING, "store_result" ),
	DEFINE_KEYFIELD( m_triggerOnFail, FIELD_STRING, "trigger_on_fail" ),
	DEFINE_KEYFIELD( m_min, FIELD_STRING, "min_value" ),
	DEFINE_KEYFIELD( m_max, FIELD_STRING, "max_value" ),
	DEFINE_KEYFIELD( m_clampPolicy, FIELD_INTEGER, "clamp_policy" ),
	DEFINE_KEYFIELD( m_vectorMode, FIELD_INTEGER, "vector_mode" ),
	DEFINE_KEYFIELD( m_resultCast, FIELD_INTEGER, "result_cast_mode" ),
END_DATADESC()

void CCalcEvalNumber::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "left_operand" ))
		m_operands[0] = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "right_operand" ))
		m_operands[1] = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "third_operand" ))
		m_operands[2] = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "operation" ))
		m_operation = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "store_result" ))
		m_storeIn = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trigger_on_fail" ))
		m_triggerOnFail = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "min_value" ))
		m_min = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "max_value" ))
		m_max = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "clamp_policy" ))
		m_clampPolicy = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "vector_mode" ))
		m_vectorMode = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "first_cast_mode" ))
		m_operandCasts[0] = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "second_cast_mode" ))
		m_operandCasts[1] = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "third_cast_mode" ))
		m_operandCasts[2] = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "result_cast_mode" ))
		m_resultCast = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CCalcEvalNumber::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	float result;
	if( CalcRatio( pActivator, &result ))
	{
		if( !FStringNull( m_storeIn ))
			UTIL_FireTargets( m_storeIn, pActivator, this, USE_SET, result );
		if( !FStringNull( pev->target ))
			UTIL_FireTargets( pev->target, pActivator, this, USE_TOGGLE );
	}
	else if( !FStringNull( m_triggerOnFail ))
		UTIL_FireTargets( m_triggerOnFail, pActivator, this, USE_TOGGLE );
}

bool CCalcEvalNumber::CalcRatio( CBaseEntity *locus, float *result )
{
	if( FStringNull( m_operands[0] ) || FStringNull( m_operands[1] ))
	{
		ALERT( at_error, "calc_eval_number \"%s\" needs left_operand and right_operand\n", GetTargetname( ));
		return false;
	}

	float value = 0.0f;
	for( int i = 0; i < 3; i++ )
	{
		float operand;
		if( FStringNull( m_operands[i] ))
			continue;
		if( !TryCalcLocus_Ratio( this, locus, STRING( m_operands[i] ), operand ))
			return false;

		operand = locus::Cast( operand, m_operandCasts[i] );
		if( i == 0 )
			value = operand;
		else if( !locus::Operate( value, operand, m_operation ))
		{
			ALERT( at_console, "calc_eval_number \"%s\": the operation %d has no result\n", GetTargetname(), m_operation );
			return false;
		}
	}

	if( !Locus_Clamp( this, locus, value, m_min, m_max, m_clampPolicy ))
		return false;
	*result = locus::Cast( value, m_resultCast );
	return true;
}

bool CCalcEvalNumber::CalcVector( CBaseEntity *locus, Vector &result )
{
	float value;
	if( m_vectorMode < 1 || m_vectorMode > 3 )
	{
		ALERT( at_error, "calc_eval_number \"%s\" is used as a vector, but vector_mode is not set\n", GetTargetname( ));
		return false;
	}
	if( !CalcRatio( locus, &value ))
		return false;
	result = g_vecZero;
	result[m_vectorMode - 1] = value;
	return true;
}
