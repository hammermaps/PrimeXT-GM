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
#include "pitdrone_spike.h"
#include "entity_sounds.h"
#include "entity_templates.h"
#include "skill_values.h"
#include "visuals.h"

constexpr float TIME_IN_WALL = 10.0f;

static const sound_script_default_t SOUND_HIT_WORLD = { "PitDrone.SpikeHitWorld", CHAN_WEAPON, { "weapons/xbow_hit1.wav" }, { 120, 140 } };
static const sound_script_default_t SOUND_HIT_BODY = { "PitDrone.SpikeHitBody", CHAN_WEAPON,
	{ "weapons/xbow_hitbod1.wav", "weapons/xbow_hitbod2.wav" }, { 120, 140 } };

static const visual_default_t VISUAL_SPIKE = visual_default_t( "Pitdrone.Spike" ).Model( "models/pit_drone_spike.mdl" );
static const visual_default_t VISUAL_TRAIL = visual_default_t( "Pitdrone.SpikeTrail" ).Model( "sprites/spike_trail.spr" )
	.Beam( 1, 0, 0 ).Life( 0.2f ).Color( 197, 194, 11 ).Alpha( 192 );

LINK_ENTITY_TO_CLASS( pitdronespike, CPitdroneSpike );

BEGIN_DATADESC( CPitdroneSpike )
	DEFINE_FUNCTION( SpikeTouch ),
	DEFINE_FUNCTION( StartTrail ),
END_DATADESC()

void CPitdroneSpike::Precache( void )
{
	PrecacheVisual( VISUAL_SPIKE );
	PrecacheVisual( VISUAL_TRAIL );
	PrecacheSoundScript( SOUND_HIT_WORLD );
	PrecacheSoundScript( SOUND_HIT_BODY );
}

void CPitdroneSpike::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "pitdronespike" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;
	ApplyVisual( this, GetVisual( VISUAL_SPIKE ));
	pev->frame = 0;
	UTIL_SetSize( pev, Vector( -4.0f, -4.0f, -4.0f ), Vector( 4.0f, 4.0f, 4.0f ));

	SetTouch( &CPitdroneSpike::SpikeTouch );
	SetThink( &CPitdroneSpike::StartTrail );	// the client has to know the entity first
	pev->nextthink = gpGlobals->time + 0.01f;
}

CPitdroneSpike *CPitdroneSpike::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity )
{
	CPitdroneSpike *spike = GetClassPtr( (CPitdroneSpike *)NULL );
	EntityTemplates_Inherit( spike, owner );
	spike->pev->owner = owner->edict();
	spike->Spawn();
	UTIL_SetOrigin( spike, origin );
	spike->SetAbsAngles( angles );
	spike->SetAbsVelocity( velocity );
	return spike;
}

void CPitdroneSpike::StartTrail( void )
{
	SendVisualTrail( this, 0, GetVisual( VISUAL_TRAIL ));
	SetThink( NULL );
}

void CPitdroneSpike::SpikeTouch( CBaseEntity *pOther )
{
	SetTouch( NULL );
	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time;

	if( pOther->pev->takedamage )
	{
		const float damage = pev->dmg > 0.0f ? pev->dmg : SkillValue( "pitdrone_dmg_spit" );
		pOther->TakeDamage( pev, FNullEnt( pev->owner ) ? pev : VARS( pev->owner ), damage, DMG_GENERIC | DMG_NEVERGIB );
		EmitSoundScript( SOUND_HIT_BODY.name );
		return;
	}

	EmitSoundScript( SOUND_HIT_WORLD.name );
	if( pOther->entindex() == 0)
	{
		// stays in the wall for a while
		const Vector direction = GetAbsVelocity().Normalize();
		UTIL_SetOrigin( this, GetAbsOrigin() - direction * 6.0f );
		Vector angles = UTIL_VecToAngles( direction );
		angles.z = RANDOM_LONG( 0, 360 );
		SetAbsAngles( angles );
		pev->solid = SOLID_NOT;
		SetAbsVelocity( g_vecZero );
		SetThink( &CBaseEntity::SUB_StartFadeOut );
		pev->nextthink = gpGlobals->time + TIME_IN_WALL;
	}
}
