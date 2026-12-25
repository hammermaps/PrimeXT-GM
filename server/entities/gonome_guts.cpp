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
#include "gonome_guts.h"
#include "monsters.h"
#include "entity_sounds.h"
#include "entity_templates.h"
#include "skill_values.h"
#include "visuals.h"

static const visual_default_t VISUAL_GUTS = visual_default_t( "Gonome.Guts" ).Model( "sprites/bigspit.spr" )
	.RenderMode( kRenderTransAlpha ).Color( 255, 0, 0 ).Alpha( 255 ).Scale( 0.5f );

LINK_ENTITY_TO_CLASS( gonomeguts, CGonomeGuts );

void CGonomeGuts::Precache( void )
{
	PrecacheVisual( VISUAL_GUTS );
	PrecacheSoundScript( "Gonome.SpitTouch", SOUND_NPC_SPIT_TOUCH );
	PrecacheSoundScript( "Gonome.SpitHit", SOUND_NPC_SPIT_HIT );
}

void CGonomeGuts::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "gonomeguts" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;
	ApplyVisual( this, GetVisual( VISUAL_GUTS ));
	pev->frame = 0;
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	m_maxFrame = MODEL_FRAMES( pev->modelindex ) - 1;
}

CGonomeGuts *CGonomeGuts::Create( CBaseEntity *owner, const Vector &origin )
{
	CGonomeGuts *guts = GetClassPtr( (CGonomeGuts *)NULL );
	EntityTemplates_Inherit( guts, owner );
	guts->Spawn();
	guts->pev->owner = owner->edict();
	UTIL_SetOrigin( guts, origin );
	return guts;
}

CGonomeGuts *CGonomeGuts::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &velocity )
{
	CGonomeGuts *guts = Create( owner, origin );
	guts->Throw( origin, velocity );
	return guts;
}

void CGonomeGuts::Hold( CBaseEntity *owner )
{
	pev->solid = SOLID_NOT;
	pev->skin = owner->entindex();
	pev->body = 1;
	pev->aiment = owner->edict();
	pev->movetype = MOVETYPE_FOLLOW;
}

void CGonomeGuts::Throw( const Vector &origin, const Vector &velocity )
{
	pev->solid = SOLID_BBOX;
	pev->skin = 0;
	pev->body = 0;
	pev->aiment = NULL;
	pev->movetype = MOVETYPE_FLY;
	UTIL_SetOrigin( this, origin );
	SetAbsVelocity( velocity );
	SetThink( &CSquidSpit::Animate );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CGonomeGuts::Touch( CBaseEntity *pOther )
{
	if( pev->solid == SOLID_NOT )
		return;

	EmitSoundScript( "Gonome.SpitTouch" );
	EmitSoundScript( "Gonome.SpitHit" );

	if( !pOther->pev->takedamage )
	{
		TraceResult tr;
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + GetAbsVelocity() * 10.0f, dont_ignore_monsters, edict(), &tr );
		UTIL_BloodDecalTrace( &tr, BLOOD_COLOR_RED );
		UTIL_BloodDrips( tr.vecEndPos, UTIL_RandomBloodVector(), BLOOD_COLOR_RED, 35 );
	}
	else
	{
		const float damage = pev->dmg > 0.0f ? pev->dmg : SkillValue( "gonome_dmg_guts" );
		pOther->TakeDamage( pev, FNullEnt( pev->owner ) ? pev : VARS( pev->owner ), damage, DMG_GENERIC );
	}

	SetTouch( NULL );
	pev->solid = SOLID_NOT;
	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time;
}
