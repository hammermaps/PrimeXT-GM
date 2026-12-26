/*
calc_velocity_path.cpp - way from one position to another
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CCalcVelocityPath : public CPointEntity
{
	DECLARE_CLASS( CCalcVelocityPath, CPointEntity );
public:
	void Spawn( void ) override;
	bool CalcVelocity( CBaseEntity *locus, Vector *result ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	string_t	m_factor = 0;
};

LINK_ENTITY_TO_CLASS( calc_velocity_path, CCalcVelocityPath );

BEGIN_DATADESC( CCalcVelocityPath )
	DEFINE_KEYFIELD( m_factor, FIELD_STRING, "factor" ),
END_DATADESC()

void CCalcVelocityPath::KeyValue( KeyValueData *pkvd )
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

void CCalcVelocityPath::Spawn( void )
{
	BaseClass::Spawn();

	// "noise" of the reference is a sound field of the engine, which would be precached after loading
	if( !FStringNull( pev->noise ))
		m_factor = pev->noise;
	pev->noise = NULL_STRING;
}

bool CCalcVelocityPath::CalcVelocity( CBaseEntity *locus, Vector *result )
{
	Vector start = GetAbsOrigin(), way;
	float factor = 1.0f;

	if( !FStringNull( pev->target ) && !TryCalcLocus_Position( this, locus, GetTarget(), start ))
		return false;
	if( !FStringNull( m_factor ) && !TryCalcLocus_Ratio( this, locus, STRING( m_factor ), factor ))
		return false;

	if( pev->armorvalue == 1.0f )
	{
		if( !TryCalcLocus_Velocity( this, locus, GetNetname(), way ))
			return false;
	}
	else
	{
		if( !TryCalcLocus_Position( this, locus, GetNetname(), way ))
			return false;
		way -= start;
	}

	const float length = way.Length();
	if( length > 0.0f )
	{
		switch( (int)pev->health )
		{
		case 1: factor /= length; break;	// length 1
		case 2: factor /= length * length; break;	// 1 / length
		case 3: factor /= length * length * length; break;	// 1 / length^2
		case 4: factor *= length; break;	// length^2
		}
	}
	way = way * factor;

	const int blocker = (int)pev->frags;	// 1 walls, 2 and glass, 3 and monsters, 4 all
	if( blocker > 0 )
	{
		TraceResult tr;
		UTIL_TraceLine( start, start + way, blocker >= 3 ? dont_ignore_monsters : ignore_monsters,
			blocker == 2 || blocker == 4 ? dont_ignore_glass : ignore_glass, locus ? locus->edict() : NULL, &tr );
		way = tr.vecEndPos - start;
	}
	*result = way;
	return true;
}
