/*
calc_velocity_polar.cpp - turns a velocity
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CCalcVelocityPolar : public CPointEntity
{
	DECLARE_CLASS( CCalcVelocityPolar, CPointEntity );
public:
	void Spawn( void ) override;
	bool CalcVelocity( CBaseEntity *locus, Vector *result ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	string_t	m_factor = 0;
};

LINK_ENTITY_TO_CLASS( calc_velocity_polar, CCalcVelocityPolar );

BEGIN_DATADESC( CCalcVelocityPolar )
	DEFINE_KEYFIELD( m_factor, FIELD_STRING, "factor" ),
END_DATADESC()

void CCalcVelocityPolar::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "factor" ))
		m_factor = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CCalcVelocityPolar::Spawn( void )
{
	BaseClass::Spawn();

	// "noise" of the reference is a sound field of the engine, which would be precached after loading
	if( !FStringNull( pev->noise ))
		m_factor = pev->noise;
	pev->noise = NULL_STRING;
}

bool CCalcVelocityPolar::CalcVelocity( CBaseEntity *locus, Vector *result )
{
	Vector base, offset = g_vecZero;
	float factor = 1.0f;

	if( !TryCalcLocus_Velocity( this, locus, GetNetname(), base ))
		return false;
	if( !FStringNull( pev->message ) && !TryCalcLocus_Velocity( this, locus, GetMessage(), offset ))
		return false;
	if( !FStringNull( m_factor ) && !TryCalcLocus_Ratio( this, locus, STRING( m_factor ), factor ))
		return false;
	if( !FBitSet( pev->spawnflags, 1 ))	// normalize
		factor *= base.Length();

	// angles of a direction look up with a positive pitch, view angles down
	Vector angles = UTIL_VecToAngles( base );
	angles.x = -angles.x;
	UTIL_MakeVectors( angles + GetAbsAngles( ));
	*result = gpGlobals->v_forward * factor + offset;
	return true;
}
