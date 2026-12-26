/*
calc_subvelocity.cpp - velocity or direction of an entity
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

#define SF_CALCVELOCITY_NORMALIZE	BIT( 0 )
#define SF_CALCVELOCITY_FLIPZ		BIT( 1 )
#define SF_CALCVELOCITY_DISCARDX	BIT( 2 )
#define SF_CALCVELOCITY_DISCARDY	BIT( 3 )
#define SF_CALCVELOCITY_DISCARDZ	BIT( 4 )

class CCalcSubVelocity : public CPointEntity
{
	DECLARE_CLASS( CCalcSubVelocity, CPointEntity );
public:
	void Spawn( void ) override;
	bool CalcVelocity( CBaseEntity *locus, Vector *result ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	string_t	m_factor = 0;
};

LINK_ENTITY_TO_CLASS( calc_subvelocity, CCalcSubVelocity );

BEGIN_DATADESC( CCalcSubVelocity )
	DEFINE_KEYFIELD( m_factor, FIELD_STRING, "factor" ),
END_DATADESC()

void CCalcSubVelocity::KeyValue( KeyValueData *pkvd )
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

void CCalcSubVelocity::Spawn( void )
{
	BaseClass::Spawn();

	// "noise" of the reference is a sound field of the engine, which would be precached after loading
	if( !FStringNull( pev->noise ))
		m_factor = pev->noise;
	pev->noise = NULL_STRING;
}

bool CCalcSubVelocity::CalcVelocity( CBaseEntity *locus, Vector *result )
{
	CBaseEntity *subject = FStringNull( pev->netname ) ? locus : UTIL_FindEntityByTargetname( NULL, GetNetname(), locus );
	if( !subject )
	{
		ALERT( at_console, "calc_subvelocity \"%s\": no entity \"%s\"\n", GetTargetname(), GetNetname( ));
		return false;
	}

	Vector value, origin, angles;
	bool useAngles = true;
	switch( pev->impulse )
	{
	case 1: angles = subject->GetAbsAngles(); break;
	case 2: angles = subject->pev->v_angle; break;
	case 5: case 6: case 7: case 8:
		if( !Locus_Attachment( this, subject, pev->impulse - 5, origin, angles ))
			return false;
		break;
	case 10:
		useAngles = false;
		// the subject is the activator for the other entity, too
		if( subject == this || !TryCalcLocus_Velocity( this, subject, "*locus", value ))
			return false;
		break;
	default:
		useAngles = false;
		value = subject->GetAbsVelocity();
		break;
	}
	if( useAngles )
	{
		UTIL_MakeVectors( angles );
		value = gpGlobals->v_forward;
	}

	if( FBitSet( pev->spawnflags, SF_CALCVELOCITY_NORMALIZE ))
		value = value.Normalize();

	// from here on names mean the subject, as in Spirit of Half-Life
	float factor = 1.0f;
	Vector offset = g_vecZero;
	if( !FStringNull( m_factor ) && !TryCalcLocus_Ratio( this, subject, STRING( m_factor ), factor ))
		return false;
	if( !FStringNull( pev->message ) && !TryCalcLocus_Velocity( this, subject, GetMessage(), offset ))
		return false;

	value = value * factor + offset;
	if( FBitSet( pev->spawnflags, SF_CALCVELOCITY_DISCARDX )) value.x = 0.0f;
	if( FBitSet( pev->spawnflags, SF_CALCVELOCITY_DISCARDY )) value.y = 0.0f;
	if( FBitSet( pev->spawnflags, SF_CALCVELOCITY_DISCARDZ )) value.z = 0.0f;
	if( FBitSet( pev->spawnflags, SF_CALCVELOCITY_FLIPZ )) value.z = -value.z;
	*result = value;
	return true;
}
