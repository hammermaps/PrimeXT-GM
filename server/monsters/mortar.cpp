/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
/*

===== mortar.cpp ========================================================

  the "LaBuznik" mortar device              

*/

#include "mortar.h"
#include "visuals.h"
#include "beam.h"

LINK_ENTITY_TO_CLASS( monster_mortar, CMortar );

static const visual_default_t VISUAL_BEAM = visual_default_t( "Mortar.Beam" ).Model( "sprites/lgtning.spr" )
	.Color( 255, 160, 100 ).Alpha( 128 ).Beam( 40, 0 ).Life( 0.1f );

BEGIN_DATADESC( CMortar )
	DEFINE_FUNCTION( MortarExplode ),
END_DATADESC()

void CMortar::Spawn( )
{
	pev->movetype	= MOVETYPE_NONE;
	pev->solid		= SOLID_NOT;

	pev->dmg		= 200;

	SetThink( &CMortar::MortarExplode );
	pev->nextthink = 0;

	Precache( );


}

void CMortar::Precache( )
{
	PrecacheVisual( VISUAL_BEAM );
}

void CMortar::MortarExplode( void )
{
	Vector absOrigin = GetAbsOrigin();

	// mortar beam
	const visual_t *visual = GetVisual( VISUAL_BEAM );
	CBeam *pBeam = CreateBeamFromVisual( visual );
	if( pBeam )
	{
		pBeam->PointsInit( absOrigin, absOrigin + Vector( 0, 0, 1024 ));
		pBeam->LiveForTime( Visual_Pick( visual->life ));
		pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
	}

	TraceResult tr;
	UTIL_TraceLine( absOrigin + Vector( 0, 0, 1024 ), absOrigin - Vector( 0, 0, 1024 ), dont_ignore_monsters, edict(), &tr );

	Explode( &tr, DMG_BLAST | DMG_MORTAR );
	UTIL_ScreenShake( tr.vecEndPos, 25.0, 150.0, 1.0, 750 );
}
