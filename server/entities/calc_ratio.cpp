/*
calc_ratio.cpp - changes a number, for example with a factor or limits
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CCalcRatio : public CPointEntity
{
	DECLARE_CLASS( CCalcRatio, CPointEntity );
public:
	void Spawn( void ) override;
	bool CalcRatio( CBaseEntity *locus, float *result ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	string_t	m_min = 0;
	string_t	m_max = 0;
	int	m_baseCast = 0;
	int	m_resultCast = 0;
};

LINK_ENTITY_TO_CLASS( calc_ratio, CCalcRatio );

BEGIN_DATADESC( CCalcRatio )
	DEFINE_KEYFIELD( m_min, FIELD_STRING, "min_value" ),
	DEFINE_KEYFIELD( m_max, FIELD_STRING, "max_value" ),
	DEFINE_KEYFIELD( m_baseCast, FIELD_INTEGER, "base_cast_mode" ),
	DEFINE_KEYFIELD( m_resultCast, FIELD_INTEGER, "result_cast_mode" ),
END_DATADESC()

void CCalcRatio::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "min_value" ))
		m_min = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "max_value" ))
		m_max = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "base_cast_mode" ))
		m_baseCast = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "result_cast_mode" ))
		m_resultCast = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CCalcRatio::Spawn( void )
{
	BaseClass::Spawn();

	// the names of the reference are sound fields of the engine, which would be precached after loading
	if( !FStringNull( pev->noise ))
		m_min = pev->noise;
	if( !FStringNull( pev->noise1 ))
		m_max = pev->noise1;
	pev->noise = pev->noise1 = NULL_STRING;
}

bool CCalcRatio::CalcRatio( CBaseEntity *locus, float *result )
{
	float value, offset = 0.0f, factor = 1.0f;
	if( !TryCalcLocus_Ratio( this, locus, GetTarget(), value ))
		return false;

	value = locus::Cast( value, m_baseCast );
	if( !locus::Transform( value, pev->impulse ))
	{
		ALERT( at_console, "calc_ratio \"%s\": the transformation has no result\n", GetTargetname( ));
		return false;
	}

	if( !FStringNull( pev->netname ) && !TryCalcLocus_Ratio( this, locus, GetNetname(), offset ))
		return false;
	if( !FStringNull( pev->message ) && !TryCalcLocus_Ratio( this, locus, GetMessage(), factor ))
		return false;

	value = ( value + offset ) * factor;
	if( !Locus_Clamp( this, locus, value, m_min, m_max, (int)pev->frags ))
		return false;
	*result = locus::Cast( value, m_resultCast );
	return true;
}
