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
#include "spore.h"
#include "soundent.h"
#include "env_sprite.h"
#include "entity_templates.h"
#include "skill_values.h"
#include "visuals.h"

static const sound_script_default_t SOUND_BOUNCE = { "Spore.Bounce", CHAN_VOICE, { "weapons/splauncher_bounce.wav" }, PITCH_NORM, 0.25f };
static const sound_script_default_t SOUND_IMPACT = { "Spore.Impact", CHAN_WEAPON, { "weapons/splauncher_impact.wav" } };

static const visual_default_t VISUAL_SPORE = visual_default_t( "Spore.Model" ).Model( "models/spore.mdl" );
static const visual_default_t VISUAL_GLOW = visual_default_t( "Spore.Sprite" ).Model( "sprites/glow01.spr" )
	.RenderMode( kRenderTransAdd ).Color( 180, 180, 40 ).Alpha( 100 ).RenderFx( kRenderFxDistort ).Scale( 0.8f );
static const visual_default_t VISUAL_BLOW = visual_default_t( "Spore.Blow" ).Model( "sprites/spore_exp_01.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 128 ).Scale( 2.0f ).Framerate( 10.0f );
static const visual_default_t VISUAL_BLOW_ALT = visual_default_t( "Spore.BlowAlt" ).Model( "sprites/spore_exp_c_01.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 128 ).Scale( 2.0f ).Framerate( 10.0f );
static const visual_default_t VISUAL_SPRAY = visual_default_t( "Spore.Spray" ).Model( "sprites/tinyspit.spr" )
	.RenderMode( kRenderTransAlpha ).Color( 255, 255, 255 ).Alpha( 255 ).RenderFx( kRenderFxNoDissipation );
static const visual_default_t VISUAL_TRAIL = visual_default_t( "Spore.Trail" ).Model( "sprites/tinyspit.spr" )
	.RenderMode( kRenderTransAlpha ).Color( 255, 255, 255 ).Alpha( 255 ).RenderFx( kRenderFxNoDissipation );
static const visual_default_t VISUAL_LIGHT = visual_default_t( "Spore.Light" ).Radius( 100.0f ).Color( 15, 220, 40 ).Life( 0.5f ).Decay( 100.0f );

constexpr float BLAST_RADIUS = 200.0f;

LINK_ENTITY_TO_CLASS( spore, CSpore );

BEGIN_DATADESC( CSpore )
	DEFINE_FIELD( m_type, FIELD_INTEGER ),
	DEFINE_FIELD( m_explodeTime, FIELD_TIME ),
	DEFINE_FIELD( m_soundTime, FIELD_TIME ),
	DEFINE_FIELD( m_hSprite, FIELD_EHANDLE ),
	DEFINE_FUNCTION( FlyThink ),
	DEFINE_FUNCTION( ExplodeSpore ),
	DEFINE_FUNCTION( RocketTouch ),
	DEFINE_FUNCTION( SporeTouch ),
END_DATADESC()

void CSpore::Precache( void )
{
	for( const visual_default_t *visual : { &VISUAL_SPORE, &VISUAL_GLOW, &VISUAL_BLOW, &VISUAL_BLOW_ALT, &VISUAL_SPRAY, &VISUAL_TRAIL, &VISUAL_LIGHT } )
		PrecacheVisual( *visual );
	PrecacheSoundScript( SOUND_BOUNCE );
	PrecacheSoundScript( SOUND_IMPACT );
}

void CSpore::Spawn( void )
{
	Precache();

	pev->classname = MAKE_STRING( "spore" );
	pev->movetype = m_type == ROCKET ? MOVETYPE_FLY : MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;
	ApplyVisual( this, GetVisual( VISUAL_SPORE ));
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	RelinkEntity( TRUE );

	if( m_type == THROWN )
	{
		pev->gravity = 0.5f;
		pev->friction = 0.7f;
	}
	else
		pev->gravity = 1.0f;

	if( m_type == ROCKET )
		SetTouch( &CSpore::RocketTouch );
	else
		SetTouch( &CSpore::SporeTouch );
	if( m_explodeTime <= 0.0f )
		m_explodeTime = gpGlobals->time + ( m_type == THROWN ? 4.0f : 2.0f );
	m_soundTime = gpGlobals->time;
	m_fRegisteredSound = FALSE;

	if( CSprite *sprite = CreateSpriteFromVisual( GetVisual( VISUAL_GLOW ), GetAbsOrigin( )))
	{
		sprite->SetAttachment( edict(), 0 );
		m_hSprite = sprite;
	}

	SetThink( &CSpore::FlyThink );
	pev->nextthink = gpGlobals->time + 0.01f;
}

CSpore *CSpore::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity, Type type, float time )
{
	CSpore *spore = GetClassPtr( (CSpore *)NULL );
	UTIL_SetOrigin( spore, origin );
	spore->SetAbsAngles( angles );
	spore->pev->owner = owner->edict();
	spore->m_type = type;
	if( time > 0.0f )
		spore->m_explodeTime = gpGlobals->time + time;
	EntityTemplates_Inherit( spore, owner );
	spore->Spawn();
	spore->SetAbsVelocity( velocity );
	return spore;
}

void CSpore::FlyThink( void )
{
	pev->nextthink = gpGlobals->time + 0.03f;
	if( m_type == ROCKET || gpGlobals->time <= m_explodeTime )
		SendVisualSpray( GetAbsOrigin(), GetAbsVelocity().Normalize(), GetVisual( VISUAL_TRAIL ), 2, 20, 80 );
	else
		ExplodeSpore();
}

void CSpore::ExplodeSpore( void )
{
	SetTouch( NULL );
	UTIL_Remove( m_hSprite );
	m_hSprite = NULL;
	EmitSoundScript( SOUND_IMPACT.name );

	const Vector origin = GetAbsOrigin();
	Vector direction = GetAbsVelocity().Normalize();
	if( direction == g_vecZero )
		direction = Vector( 0.0f, 0.0f, -1.0f );	// lies on the floor

	TraceResult tr;
	UTIL_TraceLine( origin, origin + direction * ( m_type == ROCKET ? 32.0f : 64.0f ), dont_ignore_monsters, edict(), &tr );
	if( tr.flFraction < 1.0f )
	{
		// these decals belong to Opposing Force
		const bool hasDecals = DECAL_INDEX( "{spr_splt1" ) >= 0;
		UTIL_DecalTrace( &tr, hasDecals ? va( "{spr_splt%d", RANDOM_LONG( 1, 3 )) : va( "{yblood%d", RANDOM_LONG( 5, 6 )));
	}

	SendVisualSpray( origin, tr.vecPlaneNormal, GetVisual( VISUAL_SPRAY ), 100, 40, 180 );
	SendVisualLight( origin, GetVisual( VISUAL_LIGHT ));
	SendVisualSprite( origin, GetVisual( RANDOM_LONG( 0, 1 ) ? VISUAL_BLOW : VISUAL_BLOW_ALT ));
	SendVisualSpray( origin, Vector( RANDOM_FLOAT( -1.0f, 1.0f ), 1.0f, RANDOM_FLOAT( -1.0f, 1.0f )), GetVisual( VISUAL_TRAIL ), 2, 20, 80 );

	::RadiusDamage( origin, pev, FNullEnt( pev->owner ) ? pev : VARS( pev->owner ), pev->dmg > 0.0f ? pev->dmg : SkillValue( "plr_spore" ), BLAST_RADIUS, CLASS_NONE, DMG_BLAST | DMG_ALWAYSGIB );

	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time;
}

void CSpore::RocketTouch( CBaseEntity *pOther )
{
	if( pOther->pev->takedamage != DAMAGE_NO )
		pOther->TakeDamage( pev, FNullEnt( pev->owner ) ? pev : VARS( pev->owner ), SkillValue( "plr_spore_direct" ), DMG_GENERIC );
	ExplodeSpore();
}

void CSpore::SporeTouch( CBaseEntity *pOther )
{
	if( pOther->pev->takedamage != DAMAGE_NO )
	{
		RocketTouch( pOther );
		return;
	}
	if( pOther->edict() == pev->owner )
		return;

	if( gpGlobals->time > m_soundTime )
	{
		CSoundEnt::InsertSound( bits_SOUND_DANGER, GetAbsOrigin(), (int)BLAST_RADIUS, 0.3f );
		m_soundTime = gpGlobals->time + 1.0f;
	}
	if( FBitSet( pev->flags, FL_ONGROUND ))
		SetAbsVelocity( GetAbsVelocity() * 0.5f );
	else
		EmitSoundScript( SOUND_BOUNCE.name );
}

void CSpore::UpdateOnRemove( void )
{
	BaseClass::UpdateOnRemove();
	UTIL_Remove( m_hSprite );
	m_hSprite = NULL;
}
