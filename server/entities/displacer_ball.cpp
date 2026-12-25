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
#include "displacer_ball.h"
#include "monsters.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"
#include "beam.h"
#include "scripted_sequence.h"
#include "entity_templates.h"
#include "skill_values.h"
#include "visuals.h"

extern edict_t *EntSelectSpawnPoint( CBaseEntity *pPlayer );

static const sound_script_default_t SOUND_IMPACT = { "DisplacerBall.Impact", CHAN_WEAPON, { "weapons/displacer_impact.wav" }, PITCH_NORM, { 0.8f, 0.9f } };
static const sound_script_default_t SOUND_EXPLODE = { "DisplacerBall.Explode", CHAN_WEAPON, { "weapons/displacer_teleport.wav" }, PITCH_NORM, { 0.8f, 0.9f } };

static const visual_default_t VISUAL_BALL = visual_default_t( "DisplacerBall.Sprite" ).Model( "sprites/exit1.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 255 ).Scale( 0.75f ).Framerate( 10.0f );
static const visual_default_t VISUAL_ARM_BEAM = visual_default_t( "DisplacerBall.ArmBeam" ).Model( "sprites/lgtning.spr" )
	.Beam( 30, 80 ).Color( 96, 128, 16 ).Alpha( 255 );
static const visual_default_t VISUAL_HIT_BEAM = visual_default_t( "DisplacerBall.HitBeam" ).Model( "sprites/lgtning.spr" )
	.Beam( 30, 10 ).Color( 255, 255, 255 ).Alpha( 255 );
static const visual_default_t VISUAL_RING = visual_default_t( "DisplacerBall.Ring" ).Model( "sprites/disp_ring.spr" )
	.Life( 0.3f ).Beam( 36, 0 ).Color( 255, 255, 255 ).Alpha( 255 ).Wave( VISUAL_WAVE_CYLINDER );
static const visual_default_t VISUAL_LIGHT = visual_default_t( "DisplacerBall.Light" ).Radius( 160.0f ).Color( 255, 180, 96 ).Life( 1.0f ).Decay( 100.0f );

LINK_ENTITY_TO_CLASS( displacer_ball, CDisplacerBall );

BEGIN_DATADESC( CDisplacerBall )
	DEFINE_AUTO_ARRAY( m_hBeams, FIELD_EHANDLE ),
	DEFINE_FIELD( m_nextBeam, FIELD_INTEGER ),
	DEFINE_FIELD( m_hTarget, FIELD_EHANDLE ),
	DEFINE_FIELD( m_animTime, FIELD_TIME ),
	DEFINE_FUNCTION( FlyThink ),
	DEFINE_FUNCTION( BallTouch ),
	DEFINE_FUNCTION( DisplaceThink ),
	DEFINE_FUNCTION( ExplodeThink ),
END_DATADESC()

void CDisplacerBall::Precache( void )
{
	for( const visual_default_t *visual : { &VISUAL_BALL, &VISUAL_ARM_BEAM, &VISUAL_HIT_BEAM, &VISUAL_RING, &VISUAL_LIGHT } )
		PrecacheVisual( *visual );
	PrecacheSoundScript( SOUND_IMPACT );
	PrecacheSoundScript( SOUND_EXPLODE );
	PRECACHE_SOUND( "weapons/displacer_self.wav" );
}

void CDisplacerBall::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "displacer_ball" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;
	ApplyVisual( this, GetVisual( VISUAL_BALL ));
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	RelinkEntity( TRUE );
	m_animTime = gpGlobals->time;

	SetTouch( &CDisplacerBall::BallTouch );
	SetThink( &CDisplacerBall::FlyThink );
	pev->nextthink = gpGlobals->time + 0.2f;
}

CDisplacerBall *CDisplacerBall::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity )
{
	CDisplacerBall *ball = GetClassPtr( (CDisplacerBall *)NULL );
	UTIL_SetOrigin( ball, origin );
	ball->SetAbsAngles( angles );
	ball->pev->owner = owner->edict();
	EntityTemplates_Inherit( ball, owner );
	ball->Spawn();
	ball->SetAbsVelocity( velocity );
	return ball;
}

void CDisplacerBall::CreateAt( CBaseEntity *owner, const Vector &origin )
{
	Shoot( owner, origin, g_vecZero, g_vecZero )->Collapse();
}

void CDisplacerBall::FlyThink( void )
{
	ArmBeam( -1.0f );
	ArmBeam( 1.0f );
	pev->nextthink = gpGlobals->time + 0.05f;

	const int frames = MODEL_FRAMES( pev->modelindex );
	if( frames > 1 )
		pev->frame = fmod( pev->frame + ( gpGlobals->time - m_animTime ) * pev->framerate, frames );
	m_animTime = gpGlobals->time;
}

void CDisplacerBall::ArmBeam( float side )
{
	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector right = gpGlobals->v_right * side, up = gpGlobals->v_up;
	const Vector start = GetAbsOrigin() + gpGlobals->v_forward * 32.0f + right * 16.0f + up * 36.0f;
	const Vector end = start + ( right * RANDOM_FLOAT( 0.0f, 1.0f ) + up * RANDOM_FLOAT( -1.0f, 1.0f )) * 512.0f;

	TraceResult tr;
	UTIL_TraceLine( start, end, dont_ignore_monsters, edict(), &tr );
	if( tr.flFraction == 1.0f )
		return;	// nothing close enough

	CBaseEntity *hit = CBaseEntity::Instance( tr.pHit );
	const bool hurts = hit && hit->pev->takedamage != DAMAGE_NO;

	// the oldest beam makes room for the new one
	EHANDLE &slot = m_hBeams[m_nextBeam];
	UTIL_Remove( slot );
	slot = NULL;
	CBeam *beam = CreateBeamFromVisual( GetVisual( hurts ? VISUAL_HIT_BEAM : VISUAL_ARM_BEAM ));
	if( beam )
	{
		SetBits( beam->pev->spawnflags, SF_BEAM_TEMPORARY );
		if( hurts )
			beam->EntsInit( hit->entindex(), entindex( ));
		else
			beam->PointEntInit( tr.vecEndPos, entindex( ));
		slot = beam;
		m_nextBeam = ( m_nextBeam + 1 ) % MAX_BEAMS;
	}
	if( hurts )
		::RadiusDamage( tr.vecEndPos, pev, FNullEnt( pev->owner ) ? pev : VARS( pev->owner ), SkillValue( "displacer_beam_dmg" ), SkillValue( "displacer_beam_radius" ), CLASS_NONE, DMG_ENERGYBEAM );
}

// another player lands at a spawn point
static void DisplacePlayer( CBasePlayer *player )
{
	CBaseEntity *spot = CBaseEntity::Instance( EntSelectSpawnPoint( player ));
	if( !spot || spot == g_pWorld )
		return;

	EMIT_SOUND( player->edict(), CHAN_BODY, "weapons/displacer_self.wav", 1.0f, ATTN_NORM );
	const Vector origin = spot->GetAbsOrigin() + Vector( 0.0f, 0.0f, 1.0f ), angles = spot->GetAbsAngles();
	ClearBits( player->pev->flags, FL_ONGROUND );
	player->Teleport( &origin, &angles, &g_vecZero );
	player->pev->v_angle = angles;
	player->pev->fixangle = TRUE;
}

void CDisplacerBall::BallTouch( CBaseEntity *pOther )
{
	EmitSoundScript( SOUND_IMPACT.name );

	if( pOther->IsPlayer( ))
	{
		if( g_pGameRules->IsMultiplayer() && !g_pGameRules->IsCoOp( ))
			DisplacePlayer( static_cast<CBasePlayer *>( pOther ));
	}
	else if( pOther->IsDisplaceable( ))
	{
		CBaseMonster *monster = pOther->MyMonsterPointer();
		if( !monster || !monster->m_pCine || monster->m_pCine->CanInterrupt( ))
		{
			if( monster && monster->m_pCine )
				monster->m_pCine->CancelScript( true );
			m_hTarget = pOther;	// disappears a moment later
			pOther->pev->health = 0.0f;
			pOther->Killed( FNullEnt( pev->owner ) ? pev : VARS( pev->owner ), GIB_NEVER );
		}
	}
	Collapse();
}

void CDisplacerBall::Collapse( void )
{
	SetAbsVelocity( g_vecZero );
	pev->basevelocity = g_vecZero;
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	RelinkEntity( FALSE );

	SendVisualWave( GetAbsOrigin(), 800.0f, GetVisual( VISUAL_RING ));
	SendVisualLight( GetAbsOrigin(), GetVisual( VISUAL_LIGHT ));

	SetTouch( NULL );
	SetThink( &CDisplacerBall::DisplaceThink );
	pev->nextthink = gpGlobals->time + ( g_pGameRules->IsMultiplayer() ? 0.2f : 0.5f );
}

void CDisplacerBall::DisplaceThink( void )
{
	if( m_hTarget != NULL )
		UTIL_Remove( m_hTarget );
	m_hTarget = NULL;
	SetThink( &CDisplacerBall::ExplodeThink );
	pev->nextthink = gpGlobals->time + 0.2f;
}

void CDisplacerBall::ExplodeThink( void )
{
	ClearBeams();
	SetBits( pev->effects, EF_NODRAW );
	EmitSoundScript( SOUND_EXPLODE.name );

	entvars_t *attacker = FNullEnt( pev->owner ) ? pev : VARS( pev->owner );
	pev->owner = NULL;	// the explosion hurts the one who fired it too
	::RadiusDamage( GetAbsOrigin(), pev, attacker, SkillValue( "plr_displacer_other" ), SkillValue( "plr_displacer_radius" ), CLASS_NONE, DMG_BLAST | DMG_ALWAYSGIB );

	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CDisplacerBall::ClearBeams( void )
{
	for( EHANDLE &beam : m_hBeams )
	{
		UTIL_Remove( beam );
		beam = NULL;
	}
}

void CDisplacerBall::UpdateOnRemove( void )
{
	ClearBeams();
	BaseClass::UpdateOnRemove();
}
