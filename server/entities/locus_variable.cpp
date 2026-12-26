/*
locus_variable.cpp - remembers a position, a velocity and a number
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CLocusVariable : public CPointEntity
{
	DECLARE_CLASS( CLocusVariable, CPointEntity );
public:
	void Spawn( void ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	bool CalcVelocity( CBaseEntity *locus, Vector *result ) override { *result = pev->movedir; return true; }
	bool CalcRatio( CBaseEntity *locus, float *result ) override { *result = pev->frags; return true; }
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	string_t	m_position = 0;
	string_t	m_velocity = 0;
	string_t	m_ratio = 0;
	string_t	m_childName = 0;
	string_t	m_fireOnSpawn = 0;
	float	m_duration = 0;
};

LINK_ENTITY_TO_CLASS( locus_variable, CLocusVariable );

BEGIN_DATADESC( CLocusVariable )
	DEFINE_KEYFIELD( m_position, FIELD_STRING, "m_iszPosition" ),
	DEFINE_KEYFIELD( m_velocity, FIELD_STRING, "m_iszVelocity" ),
	DEFINE_KEYFIELD( m_ratio, FIELD_STRING, "m_iszRatio" ),
	DEFINE_KEYFIELD( m_childName, FIELD_STRING, "m_iszTargetName" ),
	DEFINE_KEYFIELD( m_fireOnSpawn, FIELD_STRING, "m_iszFireOnSpawn" ),
	DEFINE_KEYFIELD( m_duration, FIELD_FLOAT, "m_fDuration" ),
END_DATADESC()

void CLocusVariable::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "m_iszPosition" ))
		m_position = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszVelocity" ))
		m_velocity = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszRatio" ))
		m_ratio = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszTargetName" ))
		m_childName = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszFireOnSpawn" ))
		m_fireOnSpawn = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_fDuration" ))
		m_duration = Q_atof( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CLocusVariable::Spawn( void )
{
	BaseClass::Spawn();
	UTIL_SetMovedir( this );
}

void CLocusVariable::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Vector position = g_vecZero, velocity = g_vecZero;
	float ratio = 0.0f;

	if( !FStringNull( m_position ))
		TryCalcLocus_Position( this, pActivator, STRING( m_position ), position );
	if( !FStringNull( m_velocity ))
		TryCalcLocus_Velocity( this, pActivator, STRING( m_velocity ), velocity );
	if( !FStringNull( m_ratio ))
		TryCalcLocus_Ratio( this, pActivator, STRING( m_ratio ), ratio );

	CBaseEntity *holder = this;
	if( !FStringNull( m_childName ))
	{
		holder = CBaseEntity::Create( "locus_mark", position, g_vecZero );
		if( !holder )
			return;
		holder->pev->targetname = m_childName;
		holder->SetNextThink( m_duration );
	}

	holder->SetAbsOrigin( position );
	holder->pev->movedir = velocity;
	holder->pev->frags = ratio;
	if( !FStringNull( m_fireOnSpawn ))
		UTIL_FireTargets( m_fireOnSpawn, holder, this, USE_TOGGLE );
}

// child of a locus_variable with the values at one time
class CLocusMark : public CPointEntity
{
	DECLARE_CLASS( CLocusMark, CPointEntity );
public:
	bool CalcVelocity( CBaseEntity *locus, Vector *result ) override { *result = pev->movedir; return true; }
	bool CalcRatio( CBaseEntity *locus, float *result ) override { *result = pev->frags; return true; }
	void Think( void ) override { UTIL_Remove( this ); }
};

LINK_ENTITY_TO_CLASS( locus_mark, CLocusMark );
