/*
calc_vecfromnums.cpp - vector of three numbers
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CCalcVecFromNums : public CPointEntity
{
	DECLARE_CLASS( CCalcVecFromNums, CPointEntity );
public:
	bool CalcPosition( CBaseEntity *locus, Vector *result ) override { return CalcVector( locus, *result ); }
	bool CalcVelocity( CBaseEntity *locus, Vector *result ) override { return CalcVector( locus, *result ); }
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	bool CalcVector( CBaseEntity *locus, Vector &result );

	string_t	m_base = 0;
	int	m_vectorType = 0;
	string_t	m_x = 0;
	string_t	m_y = 0;
	string_t	m_z = 0;
};

LINK_ENTITY_TO_CLASS( calc_vecfromnums, CCalcVecFromNums );

BEGIN_DATADESC( CCalcVecFromNums )
	DEFINE_KEYFIELD( m_base, FIELD_STRING, "base_vector" ),
	DEFINE_KEYFIELD( m_vectorType, FIELD_INTEGER, "vector_type" ),
	DEFINE_KEYFIELD( m_x, FIELD_STRING, "x_value" ),
	DEFINE_KEYFIELD( m_y, FIELD_STRING, "y_value" ),
	DEFINE_KEYFIELD( m_z, FIELD_STRING, "z_value" ),
END_DATADESC()

void CCalcVecFromNums::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "base_vector" ))
		m_base = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "vector_type" ))
		m_vectorType = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "x_value" ))
		m_x = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "y_value" ))
		m_y = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "z_value" ))
		m_z = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

bool CCalcVecFromNums::CalcVector( CBaseEntity *locus, Vector &result )
{
	Vector value = g_vecZero;
	if( !FStringNull( m_base ) && !TryCalcLocus_Vector( this, locus, STRING( m_base ), value, m_vectorType ))
		return false;

	const string_t parts[3] = { m_x, m_y, m_z };
	for( int i = 0; i < 3; i++ )
	{
		float number;
		if( FStringNull( parts[i] ))
			continue;
		if( !TryCalcLocus_Ratio( this, locus, STRING( parts[i] ), number ))
			return false;
		value[i] = number;
	}
	result = value;
	return true;
}
