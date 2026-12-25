/*
env_decal.cpp - sprays a decal in a direction, as often as it is triggered
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "decals.h"
#include "locus.h"

class CEnvDecal : public CPointEntity
{
	DECLARE_CLASS( CEnvDecal, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();

private:
	const char *DecalName( void ) const;

	string_t	m_iszTexture;
};

LINK_ENTITY_TO_CLASS( env_decal, CEnvDecal );

BEGIN_DATADESC( CEnvDecal )
	DEFINE_FIELD( m_iszTexture, FIELD_STRING ),
END_DATADESC()

void CEnvDecal::KeyValue( KeyValueData *pkvd )
{
	// "noise" of the original is a sound for the engine, it must not be stored there
	if( FStrEq( pkvd->szKeyName, "noise" ) || FStrEq( pkvd->szKeyName, "texture" ))
	{
		m_iszTexture = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else BaseClass::KeyValue( pkvd );
}

const char *CEnvDecal::DecalName( void ) const
{
	int first = 0, count = 0;
	switch( pev->impulse )
	{
	case 1: first = DECAL_GUNSHOT1; count = 5; break;
	case 2: first = DECAL_BLOOD1; count = 6; break;
	case 3: first = DECAL_YBLOOD1; count = 6; break;
	case 4: first = DECAL_GLASSBREAK1; count = 3; break;
	case 5: first = DECAL_BIGSHOT1; count = 5; break;
	case 6: case 10: first = DECAL_SCORCH1; count = 2; break;
	case 7: first = DECAL_SPIT1; count = 2; break;
	case 8: case 11: first = DECAL_SMALLSCORCH1; count = 3; break;
	case 9: first = DECAL_YBLOOD5; count = 2; break;
	default: return FStringNull( m_iszTexture ) ? "" : STRING( m_iszTexture );
	}
	return gDecals[first + RANDOM_LONG( 0, count - 1 )].name;
}

void CEnvDecal::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Vector origin, dir;
	if( !TryCalcLocus_Place( this, pActivator, pev->target, origin ))
		return;

	if( !FStringNull( pev->netname ))
	{
		if( !TryCalcLocus_Velocity( this, pActivator, STRING( pev->netname ), dir ))
			return;
	}
	else
	{
		UTIL_MakeVectors( GetAbsAngles( ));
		dir = gpGlobals->v_forward;
	}

	TraceResult tr;
	UTIL_TraceLine( origin, origin + dir.Normalize() * 4000.0f, ignore_monsters, edict(), &tr );
	if( tr.flFraction >= 1.0f )
		return;

	const char *name = DecalName();
	if( *name )
		UTIL_TraceCustomDecal( &tr, name );
	else ALERT( at_error, "%s %s has no decal\n", GetClassname(), GetTargetname( ));
}
