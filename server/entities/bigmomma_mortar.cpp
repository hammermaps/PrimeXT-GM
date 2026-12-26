/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/

//=========================================================
// Mortar shot entity
//=========================================================
#include "entity_sounds.h"
#include	"bigmomma_mortar.h"
#include "visuals.h"


LINK_ENTITY_TO_CLASS( bmortar, CBMortar );

BEGIN_DATADESC( CBMortar )
	DEFINE_FIELD( m_maxFrame, FIELD_INTEGER ),
	DEFINE_FUNCTION( Animate ),
END_DATADESC()

static const visual_default_t VISUAL_MORTAR = visual_default_t( "BigMomma.Mortar" ).Model( "sprites/mommaspit.spr" )
	.RenderMode( kRenderTransAlpha ).Alpha( 255 ).Scale( 2.5f ).Framerate( 10.0f );
static const visual_default_t VISUAL_MORTAR_SPRAY = visual_default_t( "BigMomma.MortarSpray" ).Model( "sprites/mommaspout.spr" )
	.RenderMode( kRenderTransAlpha ).Color( 255, 255, 255 ).Alpha( 255 ).Scale( 1.0f );

void MortarSpray( CBaseEntity *source, const Vector &position, const Vector &direction, int count )
{
	SendVisualSpray( position, direction, source->GetVisual( VISUAL_MORTAR_SPRAY ), count, 130, 80 );
}

// ---------------------------------
//
// Mortar
//
// ---------------------------------

// UNDONE: right now this is pretty much a copy of the squid spit with minor changes to the way it does damage
void CBMortar::Precache( void )
{
	PRECACHE_MODEL( "sprites/mommaspit.spr" );
	PrecacheVisual( VISUAL_MORTAR );
	PrecacheVisual( VISUAL_MORTAR_SPRAY );
	PrecacheSoundScript( "BigMomma.SpitTouch", SOUND_NPC_SPIT_TOUCH );
	PrecacheSoundScript( "BigMomma.SpitHit", SOUND_NPC_SPIT_HIT );
}

void CBMortar:: Spawn( void )
{
	pev->movetype = MOVETYPE_TOSS;
	pev->classname = MAKE_STRING( "bmortar" );
	
	pev->solid = SOLID_BBOX;
	pev->rendermode = kRenderTransAlpha;
	pev->renderamt = 255;

	SET_MODEL(ENT(pev), "sprites/mommaspit.spr");
	pev->frame = 0;
	pev->scale = 0.5;

	UTIL_SetSize( pev, Vector( 0, 0, 0), Vector(0, 0, 0) );

	m_maxFrame = (float) MODEL_FRAMES( pev->modelindex ) - 1;
	pev->dmgtime = gpGlobals->time + 0.4;
}

void CBMortar::Animate( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	if ( gpGlobals->time > pev->dmgtime )
	{
		pev->dmgtime = gpGlobals->time + 0.2;
		MortarSpray( this, GetAbsOrigin(), -GetAbsVelocity().Normalize(), 3 );
	}
	if ( pev->frame++ )
	{
		if ( pev->frame > m_maxFrame )
		{
			pev->frame = 0;
		}
	}
}

CBMortar *CBMortar::Shoot( edict_t *pOwner, Vector vecStart, Vector vecVelocity )
{
	CBMortar *pSpit = GetClassPtr( (CBMortar *)NULL );
	pSpit->Spawn();
	
	UTIL_SetOrigin( pSpit, vecStart );
	pSpit->SetAbsVelocity( vecVelocity );
	pSpit->pev->owner = pOwner;
	ApplyVisual( pSpit, pSpit->GetVisual( VISUAL_MORTAR ));
	pSpit->SetThink( &CBMortar::Animate );
	pSpit->pev->nextthink = gpGlobals->time + 0.1;

	return pSpit;
}


void CBMortar::Touch( CBaseEntity *pOther )
{
	TraceResult tr;

	// splat sound
	EmitSoundScript( "BigMomma.SpitTouch" );
	EmitSoundScript( "BigMomma.SpitHit" );

	if ( pOther->IsBSPModel() )
	{

		// make a splat on the wall
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + GetAbsVelocity() * 10, dont_ignore_monsters, edict(), &tr );
		UTIL_DecalTrace(&tr, "{mommablob");
	}
	else
	{
		tr.vecEndPos = GetAbsOrigin();
		tr.vecPlaneNormal = -GetAbsVelocity().Normalize();
	}

	// make some flecks
	MortarSpray( this, tr.vecEndPos, tr.vecPlaneNormal, 24 );

	entvars_t *pevOwner = NULL;
	if ( pev->owner )
		pevOwner = VARS(pev->owner);

	RadiusDamage( GetAbsOrigin(), pev, pevOwner, gSkillData.bigmommaDmgBlast, gSkillData.bigmommaRadiusBlast, CLASS_NONE, DMG_ACID );
	UTIL_Remove( this );
}