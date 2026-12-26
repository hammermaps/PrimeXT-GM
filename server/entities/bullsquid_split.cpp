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
// bullsquid - big, spotty tentacle-mouthed meanie.
//=========================================================

#include "entity_sounds.h"
#include	"bullsquid_split.h"
#include "visuals.h"

LINK_ENTITY_TO_CLASS( squidspit, CSquidSpit );

static const visual_default_t VISUAL_SPIT = visual_default_t( "Bullsquid.Spit" ).Model( "sprites/bigspit.spr" )
	.RenderMode( kRenderTransAlpha ).Alpha( 255 ).Scale( 0.5f );
static const visual_default_t VISUAL_TOXIC_SPIT = visual_default_t( "Bullsquid.ToxicSpit" ).Model( "sprites/bigspit.spr" )
	.RenderMode( kRenderTransAdd ).Color( 110, 120, 0 ).Alpha( 228 ).Scale( 0.8f );
static const visual_default_t VISUAL_FLECK = visual_default_t( "Bullsquid.Fleck" ).Model( "sprites/tinyspit.spr" ).RenderMode( kRenderTransAlpha ).Color( 255, 255, 255 ).Alpha( 255 ).Scale( 1.0f );

BEGIN_DATADESC( CSquidSpit )
	DEFINE_FIELD( m_maxFrame, FIELD_INTEGER ),
	DEFINE_FUNCTION( Animate ),
END_DATADESC()

void CSquidSpit::Precache( void )
{
	for( const visual_default_t *visual : { &VISUAL_SPIT, &VISUAL_TOXIC_SPIT, &VISUAL_FLECK } )
		PrecacheVisual( *visual );
	PRECACHE_MODEL( "sprites/bigspit.spr" );
	PRECACHE_MODEL( "sprites/tinyspit.spr" );
	PrecacheSoundScript( "Bullsquid.SpitTouch", SOUND_NPC_SPIT_TOUCH );
	PrecacheSoundScript( "Bullsquid.SpitHit", SOUND_NPC_SPIT_HIT );
}

void CSquidSpit:: Spawn( void )
{
	pev->movetype = MOVETYPE_FLY;
	pev->classname = MAKE_STRING( "squidspit" );
	
	pev->solid = SOLID_BBOX;
	ApplyVisual( this, GetVisual( VISUAL_SPIT ));
	pev->frame = 0;

	UTIL_SetSize( pev, Vector( 0, 0, 0), Vector(0, 0, 0) );

	m_maxFrame = (float) MODEL_FRAMES( pev->modelindex ) - 1;
}

void CSquidSpit::Animate( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	if ( pev->frame++ )
	{
		if ( pev->frame > m_maxFrame )
		{
			pev->frame = 0;
		}
	}
}

CSquidSpit *CSquidSpit::Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity )
{
	CSquidSpit *pSpit = GetClassPtr( (CSquidSpit *)NULL );
	pSpit->Spawn();
	
	UTIL_SetOrigin( pSpit, vecStart );
	pSpit->SetAbsVelocity( vecVelocity );
	pSpit->pev->owner = ENT(pevOwner);

	pSpit->SetThink( &CSquidSpit::Animate );
	pSpit->pev->nextthink = gpGlobals->time + 0.1;
	return pSpit;
}

void CSquidSpit :: Touch ( CBaseEntity *pOther )
{
	TraceResult tr;

	// splat sound
	EmitSoundScript( "Bullsquid.SpitTouch" );
	EmitSoundScript( "Bullsquid.SpitHit" );

	if ( !pOther->pev->takedamage )
	{

		// make a splat on the wall
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + GetAbsVelocity() * 10, dont_ignore_monsters, ENT( pev ), &tr );
		UTIL_DecalTrace(&tr, "{spit1");

		// make some flecks
		SendVisualSpray( tr.vecEndPos, tr.vecPlaneNormal, GetVisual( VISUAL_FLECK ), 5, 30, 80 );
	}
	else
	{
		pOther->TakeDamage ( pev, pev, gSkillData.bullsquidDmgSpit, DMG_GENERIC );
	}

	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time;
}

LINK_ENTITY_TO_CLASS( squidtoxicspit, CSquidToxicSpit );

void CSquidToxicSpit::Spawn( void )
{
	Precache();
	BaseClass::Spawn();
	pev->classname = MAKE_STRING( "squidtoxicspit" );
	ApplyVisual( this, GetVisual( VISUAL_TOXIC_SPIT ));
}

CSquidToxicSpit *CSquidToxicSpit::Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity )
{
	CSquidToxicSpit *pSpit = GetClassPtr( (CSquidToxicSpit *)NULL );
	pSpit->Spawn();

	UTIL_SetOrigin( pSpit, vecStart );
	pSpit->SetAbsVelocity( vecVelocity );
	pSpit->pev->owner = ENT( pevOwner );

	pSpit->SetThink( &CSquidSpit::Animate );
	pSpit->pev->nextthink = gpGlobals->time + 0.1;
	return pSpit;
}

void CSquidToxicSpit::Touch( CBaseEntity *pOther )
{
	if( pOther->pev->takedamage )
	{
		pOther->TakeDamage( pev, pev, gSkillData.bullsquidDmgSpit * 1.5f, DMG_GENERIC );
		pOther->TakeDamage( pev, pev, gSkillData.bullsquidDmgSpit * 0.25f, DMG_POISON );

		// splat sound, the base only adds the damage and marks on walls
		EmitSoundScript( "Bullsquid.SpitHit" );
		SetThink( &CBaseEntity::SUB_Remove );
		pev->nextthink = gpGlobals->time;
		return;
	}

	BaseClass::Touch( pOther );
}
