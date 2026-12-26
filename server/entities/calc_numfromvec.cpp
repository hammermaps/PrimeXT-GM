/*
calc_numfromvec.cpp - one number of a vector, for example its length
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CCalcNumFromVec : public CPointEntity
{
	DECLARE_CLASS( CCalcNumFromVec, CPointEntity );
public:
	bool CalcRatio( CBaseEntity *locus, float *result ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	int	m_vectorType = 0;
};

LINK_ENTITY_TO_CLASS( calc_numfromvec, CCalcNumFromVec );

BEGIN_DATADESC( CCalcNumFromVec )
	DEFINE_KEYFIELD( m_vectorType, FIELD_INTEGER, "vector_type" ),
END_DATADESC()

void CCalcNumFromVec::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "vector_type" ))
		m_vectorType = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

bool CCalcNumFromVec::CalcRatio( CBaseEntity *locus, float *result )
{
	Vector value;
	if( !TryCalcLocus_Vector( this, locus, GetTarget(), value, m_vectorType ))
		return false;

	switch( pev->impulse )
	{
	case 0: case 1: case 2: *result = value[pev->impulse]; return true;
	case 3: *result = value.Length(); return true;
	case 4: *result = UTIL_VecToAngles( value ).x; return true;
	case 5: *result = UTIL_VecToAngles( value ).y; return true;
	}
	ALERT( at_console, "calc_numfromvec \"%s\": unknown number %d\n", GetTargetname(), pev->impulse );
	return false;
}
