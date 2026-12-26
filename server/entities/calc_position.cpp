/*
calc_position.cpp - position at an entity, for example its eyes
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CCalcPosition : public CPointEntity
{
	DECLARE_CLASS( CCalcPosition, CPointEntity );
public:
	bool CalcPosition( CBaseEntity *locus, Vector *result ) override;
};

LINK_ENTITY_TO_CLASS( calc_position, CCalcPosition );

bool CCalcPosition::CalcPosition( CBaseEntity *locus, Vector *result )
{
	CBaseEntity *subject = FStringNull( pev->netname ) ? locus : UTIL_FindEntityByTargetname( NULL, GetNetname(), locus );
	if( !subject )
	{
		ALERT( at_console, "calc_position \"%s\": no entity \"%s\"\n", GetTargetname(), GetNetname( ));
		return false;
	}

	Vector offset = g_vecZero;
	if( !FStringNull( pev->message ) && !TryCalcLocus_Velocity( this, locus, GetMessage(), offset ))
		return false;

	const Vector origin = subject->GetAbsOrigin();
	const Vector &mins = subject->pev->mins, &maxs = subject->pev->maxs;
	const Vector center = ( mins + maxs ) * 0.5f;
	Vector position, angles;

	switch( pev->impulse )
	{
	case 1: position = subject->EyePosition(); break;
	case 2: position = origin + Vector( center.x, center.y, maxs.z ); break;
	case 3: position = origin + center; break;
	case 4: position = origin + Vector( center.x, center.y, mins.z ); break;
	case 5: case 6: case 7: case 8:
		if( !Locus_Attachment( this, subject, pev->impulse - 5, position, angles ))
			return false;
		break;
	case 9:
		position = origin + Vector( RANDOM_FLOAT( mins.x, maxs.x ), RANDOM_FLOAT( mins.y, maxs.y ), RANDOM_FLOAT( mins.z, maxs.z ));
		break;
	case 10:
		// through this function, because it notices circles
		if( subject == this || !TryCalcLocus_Position( this, locus, FStringNull( pev->netname ) ? "*locus" : GetNetname(), position ))
			return false;
		break;
	case 11: position = subject->BodyTarget( origin ); break;
	default: position = origin; break;
	}

	*result = position + offset;
	return true;
}
