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
#include "shock_beam.h"
#include "monsters.h"
#include "weapons.h"
#include "gamerules.h"
#include "customentity.h"
#include "beam.h"
#include "env_sprite.h"
#include "entity_templates.h"
#include "skill_values.h"
#include "visuals.h"

static const sound_script_default_t SOUND_IMPACT = { "ShockBeam.Impact", CHAN_WEAPON, { "weapons/shock_impact.wav" }, PITCH_NORM, { 0.8f, 0.9f } };

static const visual_default_t VISUAL_SPRITE = visual_default_t( "ShockBeam.Sprite" ).Model( "sprites/flare3.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 255 ).RenderFx( kRenderFxDistort ).Scale( 0.35f );
static const visual_default_t VISUAL_BEAM1 = visual_default_t( "ShockBeam.Beam1" ).Model( "sprites/lgtning.spr" )
	.Alpha( 180 ).Beam( 60, 0, 10 ).Color( 0, 253, 253 ).BeamFlags( BEAM_FSHADEOUT );
static const visual_default_t VISUAL_BEAM2 = visual_default_t( "ShockBeam.Beam2" ).Model( "sprites/lgtning.spr" )
	.Alpha( 180 ).Beam( 20, 30, 30 ).Color( 255, 255, 157 ).BeamFlags( BEAM_FSHADEOUT );
static const visual_default_t VISUAL_LIGHT = visual_default_t( "ShockBeam.Light" ).Radius( 80.0f ).Color( 8, 253, 253 ).Life( 0.5f ).Decay( 100.0f );
static const visual_default_t VISUAL_SHELL = visual_default_t( "ShockBeam.Shell" ).Color( 0, 220, 255 ).Life( 0.5f ).Alpha( 5 ).RenderFx( kRenderFxGlowShell );

LINK_ENTITY_TO_CLASS( shock_beam, CShockBeam );

BEGIN_DATADESC( CShockBeam )
	DEFINE_ARRAY( m_hEffects, FIELD_EHANDLE, 3 ),
	DEFINE_FUNCTION( FlyThink ),
END_DATADESC()

void CShockBeam::Precache( void )
{
	PRECACHE_MODEL( "models/shock_effect.mdl" );
	for( const visual_default_t *visual : { &VISUAL_SPRITE, &VISUAL_BEAM1, &VISUAL_BEAM2, &VISUAL_LIGHT, &VISUAL_SHELL } )
		PrecacheVisual( *visual );
	PrecacheSoundScript( SOUND_IMPACT );
}

void CShockBeam::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "shock_beam" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;
	SET_MODEL( edict(), "models/shock_effect.mdl" );
	UTIL_SetSize( pev, Vector( -4.0f, -4.0f, -4.0f ), Vector( 4.0f, 4.0f, 4.0f ));
	RelinkEntity( TRUE );

	const visual_default_t *beams[] = { &VISUAL_BEAM1, &VISUAL_BEAM2 };
	for( int i = 0; i < 2; i++ )
	{
		if( CBeam *beam = CreateBeamFromVisual( GetVisual( *beams[i] )))
		{
			UTIL_SetOrigin( beam, GetAbsOrigin( ));
			beam->EntsInit( entindex(), entindex( ));
			beam->SetStartAttachment( 1 );
			beam->SetEndAttachment( 2 );
			m_hEffects[i] = beam;
		}
	}
	if( CSprite *sprite = CreateSpriteFromVisual( GetVisual( VISUAL_SPRITE ), GetAbsOrigin( )))
	{
		sprite->SetAttachment( edict(), 0 );
		m_hEffects[2] = sprite;
	}

	SetThink( &CShockBeam::FlyThink );
	pev->nextthink = gpGlobals->time + 0.01f;
}

CShockBeam *CShockBeam::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity )
{
	CShockBeam *shock = GetClassPtr( (CShockBeam *)NULL );
	UTIL_SetOrigin( shock, origin );
	shock->SetAbsAngles( angles );
	shock->pev->owner = owner->edict();
	EntityTemplates_Inherit( shock, owner );
	shock->Spawn();
	shock->SetAbsVelocity( velocity );
	return shock;
}

float CShockBeam::Damage( void )
{
	if( FNullEnt( pev->owner ) || !FBitSet( pev->owner->v.flags, FL_CLIENT ))
		return SkillValue( "shockroach" );
	if( pev->dmg > 0.0f )
		return pev->dmg;
	return SkillValue( g_pGameRules->IsMultiplayer() ? "plr_shockroachm" : "plr_shockroachs" );
}

void CShockBeam::FlyThink( void )
{
	pev->nextthink = gpGlobals->time + 0.05f;
	if( pev->waterlevel < 3 )
		return;

	// the water conducts
	EmitSoundScript( SOUND_IMPACT.name );
	::RadiusDamage( GetAbsOrigin(), pev, FNullEnt( pev->owner ) ? pev : VARS( pev->owner ), Damage() * 3.0f, 144.0f, CLASS_NONE, DMG_SHOCK | DMG_ALWAYSGIB );
	ClearEffects();
	SetTouch( NULL );
	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time;
}

void CShockBeam::Touch( CBaseEntity *pOther )
{
	if( pOther->edict() == pev->owner || pev->solid == SOLID_NOT )
		return;

	TraceResult tr = UTIL_GetGlobalTrace();
	const bool inWater = UTIL_PointContents( GetAbsOrigin( )) == CONTENTS_WATER;

	SendVisualLight( GetAbsOrigin(), GetVisual( VISUAL_LIGHT ));
	CBaseMonster *monster = pOther->MyMonsterPointer();
	if( monster && monster->IsAlive( ))
		monster->GlowShellOn( GetVisual( VISUAL_SHELL ));
	ClearEffects();

	if( pOther->pev->takedamage == DAMAGE_NO )
	{
		UTIL_DecalTrace( &tr, va( "{smscorch%d", RANDOM_LONG( 1, 3 )));
		if( !inWater )
			UTIL_Sparks( tr.vecEndPos );
	}
	else
	{
		int damageType = DMG_SHOCK;
		if( monster && !monster->IsAlive( ))
			damageType |= DMG_CLUB;	// corpses can be destroyed
		entvars_t *attacker = FNullEnt( pev->owner ) ? pev : VARS( pev->owner );
		ClearMultiDamage();
		pOther->TraceAttack( attacker, Damage(), GetAbsVelocity().Normalize(), &tr, damageType );
		ApplyMultiDamage( pev, attacker );
		if( pOther->IsPlayer() && !inWater )
			UTIL_Sparks( tr.vecEndPos );
	}
	EmitSoundScript( SOUND_IMPACT.name );

	pev->effects |= EF_NODRAW;
	pev->solid = SOLID_NOT;
	SetAbsVelocity( g_vecZero );
	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time + 0.01f;	// let the sound play
}

void CShockBeam::ClearEffects( void )
{
	for( EHANDLE &effect : m_hEffects )
	{
		UTIL_Remove( effect );
		effect = NULL;
	}
}

void CShockBeam::UpdateOnRemove( void )
{
	ClearEffects();
	BaseClass::UpdateOnRemove();
}
