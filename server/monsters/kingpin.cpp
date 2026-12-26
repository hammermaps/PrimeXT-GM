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

// Kingpin: a big leader of Xen with a shield. It throws balls of plasma that follow their victim,
// sets clusters of lightning, teleports between spots of the map and bursts when it dies.
// Ported from halflife-featureful.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "animation.h"
#include "weapons.h"
#include "beam.h"
#include "env_sprite.h"
#include "soundent.h"
#include "shake.h"
#include "gamerules.h"
#include "entity_sounds.h"
#include "visuals.h"
#include "skill_values.h"
#include "entity_templates.h"

#define KINGPIN_AE_LEFT			1
#define KINGPIN_AE_RIGHT		2
#define KINGPIN_AE_BALL_START		3
#define KINGPIN_AE_BALL_LAUNCH		4

#define KINGPIN_BALL_LIFETIME		4.5f
#define KINGPIN_BALL_DELAY		6.0f
#define KINGPIN_BALL_RADIUS		190.0f
#define KINGPIN_BALL_SPEED		275.0f
#define KINGPIN_BALL_SCALE		1.5f
#define KINGPIN_TELEPORT_INTERVAL	8.0f
#define KINGPIN_TELEPORT_DELAY		1.5f
#define KINGPIN_CLUSTER_DELAY		4.0f
#define KINGPIN_CLUSTER_DISTANCE	512.0f

#define KINGPIN_GLOWS			4
#define KINGPIN_GLOW_ALPHA		255

#define CLUSTER_PARTICLES		12
#define CLUSTER_SPEED			280.0f
#define CLUSTER_SPEED_STEP		10.0f
#define CLUSTER_DISPERSE_TIME		0.8f
#define CLUSTER_FALL_TIME		4.5f
#define CLUSTER_START_AMT		50.0f
#define CLUSTER_BEAM_AMT		220.0f

#define SF_KINGPIN_ESCAPE		SF_MONSTER_SPECIAL_FLAG	// leaves through a portal instead of dying

static const sound_script_default_t SOUNDS[] =
{
	{ "Kingpin.Idle", CHAN_VOICE, { "kingpin/kingpin_idle1.wav", "kingpin/kingpin_idle2.wav", "kingpin/kingpin_idle3.wav" } },
	{ "Kingpin.Alert", CHAN_VOICE, { "kingpin/kingpin_alert1.wav", "kingpin/kingpin_alert2.wav", "kingpin/kingpin_alert3.wav" } },
	{ "Kingpin.Pain", CHAN_VOICE, { "kingpin/kingpin_pain1.wav", "kingpin/kingpin_pain2.wav", "kingpin/kingpin_pain3.wav" } },
	{ "Kingpin.Die", CHAN_VOICE, { "kingpin/kingpin_death1.wav", "kingpin/kingpin_death2.wav" } },
	{ "Kingpin.AttackHit", CHAN_WEAPON, { "zombie/claw_strike1.wav", "zombie/claw_strike2.wav", "zombie/claw_strike3.wav" }, { 95, 104 } },
	{ "Kingpin.AttackMiss", CHAN_WEAPON, { "zombie/claw_miss1.wav", "zombie/claw_miss2.wav" }, { 95, 104 } },
	{ "Kingpin.TeleportEnter", CHAN_BODY, { "ambience/port_suckin1.wav" } },
	{ "Kingpin.TeleportExit", CHAN_BODY, { "debris/beamstart7.wav" }, 100, 1.0f, ATTN_STATIC },
	{ "Kingpin.Escape", CHAN_ITEM, { "ambience/particle_suck1.wav" } },
	{ "Kingpin.EscapeEnd", CHAN_ITEM, { "ambience/alien_humongo.wav" }, 150 },
	{ "Kingpin.PlasmaClusterAttack", CHAN_ITEM, { "debris/beamstart10.wav" }, 100, 0.7f },
	{ "Kingpin.PlasmaBall.Impact", CHAN_STATIC, { "debris/beamstart14.wav" }, { 140, 160 }, 0.5f },
	{ "Kingpin.PlasmaBall.Ambience", CHAN_WEAPON, { "kingpin/kingpin_seeker_amb.wav" } },
	{ "Kingpin.PlasmaCluster.Start", CHAN_BODY, { "debris/beamstart1.wav" }, 100, 1.0f, ATTN_STATIC },
	{ "Kingpin.PlasmaCluster.Burst", CHAN_BODY, { "debris/beamstart14.wav" }, 100, 1.0f, ATTN_STATIC },
	{ "Kingpin.PlasmaCluster.Zap", CHAN_ITEM, { "debris/zap1.wav", "debris/zap3.wav", "debris/zap8.wav" }, 120, 0.9f, ATTN_STATIC },
};

static void PrecacheKingpinSounds( void )
{
	for( const sound_script_default_t &sound : SOUNDS )
		CBaseEntity::PrecacheSoundScript( sound );
}

static const visual_default_t VISUAL_BALL = visual_default_t( "Kingpin.PlasmaBall" ).Model( "sprites/nhth1.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 255 ).Scale( 0.5f );
static const visual_default_t VISUAL_BALL_TRAIL = visual_default_t( "Kingpin.PlasmaBall.Trail" ).Model( "sprites/smoke.spr" )
	.Life( 0.6f ).Beam( 12, 0 ).Color( 255, 220, 255 ).Alpha( 180 );
static const visual_default_t VISUAL_BALL_DISK = visual_default_t( "Kingpin.PlasmaBall.ShockInner" ).Model( "sprites/shockwave.spr" )
	.Life( 0.2f ).Beam( 32, 10 ).Color( 255, 200, 255 ).Alpha( 255 ).Wave( VISUAL_WAVE_DISK );
static const visual_default_t VISUAL_BALL_RING = visual_default_t( "Kingpin.PlasmaBall.ShockOuter" ).Model( "sprites/shockwave.spr" )
	.Life( 0.2f ).Beam( 32, 10 ).Color( 255, 200, 255 ).Alpha( 255 );
static const visual_default_t VISUAL_BALL_LIGHT = visual_default_t( "Kingpin.PlasmaBall.EntLight" )
	.Radius( 128.0f ).Color( 128, 128, 255 ).Life( 0.2f ).Decay( 128 );

static const visual_default_t VISUAL_CLUSTER = visual_default_t( "Kingpin.PlasmaCluster.Sprite" ).Model( "sprites/c-tele1.spr" )
	.RenderMode( kRenderTransAdd ).Alpha( (int)CLUSTER_START_AMT ).Color( 225, 50, 175 ).Framerate( 20.0f );
static const visual_default_t VISUAL_LEFTOVER = visual_default_t( "Kingpin.PlasmaCluster.Leftover" ).Model( "sprites/redflare2.spr" )
	.RenderMode( kRenderTransAdd ).Alpha( 255 ).Color( 225, 0, 150 ).Scale( 1.5f );
static const visual_default_t VISUAL_CLUSTER_BEAM = visual_default_t( "Kingpin.PlasmaCluster.Beam" ).Model( "sprites/plasma.spr" )
	.Alpha( (int)CLUSTER_BEAM_AMT ).Color( 180, 70, 140 ).Beam( 80, 80, 30 );
static const visual_default_t VISUAL_CLUSTER_BEAM_ALT = visual_default_t( "Kingpin.PlasmaCluster.BeamAlt" ).Model( "sprites/plasma.spr" )
	.Alpha( (int)CLUSTER_BEAM_AMT ).Color( 140, 100, 225 ).Beam( 80, 80, 30 );
static const visual_default_t VISUAL_PARTICLE = visual_default_t( "Kingpin.PlasmaCluster.Particle" ).Model( "sprites/flare1.spr" )
	.Scale( 0.4f ).RenderMode( kRenderTransAdd ).Color( 240, 120, 200 ).Alpha( 220 );
static const visual_default_t VISUAL_PARTICLE_ALT = visual_default_t( "Kingpin.PlasmaCluster.ParticleAlt" ).Model( "sprites/flare1.spr" )
	.Scale( 0.4f ).RenderMode( kRenderTransAdd ).Color( 160, 130, 255 ).Alpha( 220 );
static const visual_default_t VISUAL_CLUSTER_LIGHT = visual_default_t( "Kingpin.PlasmaCluster.EntLight" )
	.Radius( 256.0f ).Color( 180, 70, 140 ).Life( 2.5f );

static const visual_default_t VISUAL_GLOW = visual_default_t( "Kingpin.Glow" ).Model( "sprites/boss_glow.spr" )
	.RenderMode( kRenderTransAdd ).Color( 0, 0, 0 ).Alpha( 0 ).RenderFx( kRenderFxNoDissipation ).Scale( 0.2f ).Framerate( 10.0f );
static const visual_default_t VISUAL_TELEPORT = visual_default_t( "Kingpin.Teleport" ).Model( "sprites/b-tele1.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 255 ).RenderFx( kRenderFxNoDissipation ).Framerate( 15.0f );
static const visual_default_t VISUAL_TELEPORT_BEAM = visual_default_t( "Kingpin.TeleportTrailBeam" ).Model( "sprites/shockwave.spr" )
	.Color( 225, 225, 255 ).Alpha( 120 ).Beam( 120, 64 ).Life( 0.7f );
static const visual_default_t VISUAL_ESCAPE = visual_default_t( "Kingpin.Escape" ).Model( "sprites/d-tele1.spr" )
	.Scale( 2.5f ).RenderMode( kRenderTransAdd ).Color( 170, 170, 255 ).Alpha( 70 ).RenderFx( kRenderFxNoDissipation ).Framerate( 10.0f );
static const visual_default_t VISUAL_ESCAPE_END = visual_default_t( "Kingpin.EscapeEnd" ).Model( "sprites/xflare3.spr" )
	.Scale( 1.25f ).RenderMode( kRenderTransAdd ).Color( 170, 255, 127 ).Alpha( 255 ).RenderFx( kRenderFxNoDissipation ).Framerate( 10.0f );
static const visual_default_t VISUAL_DEATH_BEAM = visual_default_t( "Kingpin.DeathBeam" ).Model( "sprites/lgtning.spr" )
	.Beam( 70, 80, 35 ).Color( 170, 85, 127 ).Alpha( 255 ).Life( 2.0f );
static const visual_default_t VISUAL_DEATH_END_BEAM = visual_default_t( "Kingpin.DeathEndBeam" ).Model( "sprites/lgtning.spr" )
	.Beam( 40, 80, 35 ).Color( 170, 170, 255 ).Alpha( 255 ).Life( 1.0f );
static const visual_default_t VISUAL_ESCAPE_BEAM = visual_default_t( "Kingpin.EscapeBeam" ).Model( "sprites/lgtning.spr" )
	.Beam( 40, 80, 35 ).Color( 215, 225, 145 ).Alpha( 255 ).Life( 2.0f );
static const visual_default_t VISUAL_ESCAPE_END_BEAM = visual_default_t( "Kingpin.EscapeEndBeam" ).Model( "sprites/lgtning.spr" )
	.Beam( 40, 80, 35 ).Color( 75, 210, 130 ).Alpha( 255 ).Life( 2.0f );
static const visual_default_t VISUAL_ESCAPE_WAVE = visual_default_t( "Kingpin.EscapeWave" ).Model( "sprites/shockwave.spr" )
	.Life( 0.2f ).Beam( 255, 0 ).Color( 85, 255, 127 ).Alpha( 255 );
static const visual_default_t VISUAL_ATTACK_BEAM = visual_default_t( "Kingpin.PlasmaClusterBeam" ).Model( "sprites/plasma.spr" )
	.Framerate( 10.0f ).Life( 1.0f ).Beam( 40, 80, 10 ).Color( 180, 70, 140 ).Alpha( 220 );

// a beam between two points that goes away after the life of the look
static void KingpinBeam( CBaseEntity *who, const Vector &start, const Vector &end, const visual_default_t &look )
{
	const visual_t *visual = who->GetVisual( look );
	CBeam *pBeam = CreateBeamFromVisual( visual );
	if( !pBeam )
		return;
	pBeam->PointsInit( start, end );
	pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
	pBeam->LiveForTime( Visual_Pick( visual->life ));
}

// a sprite that runs through once
static CSprite *KingpinFlash( CBaseEntity *who, const Vector &origin, const visual_default_t &look )
{
	CSprite *pSprite = CreateSpriteFromVisual( who->GetVisual( look ), origin );
	if( pSprite )
		pSprite->AnimateAndDie( pSprite->pev->framerate );
	return pSprite;
}

//=========================================================
// ball of plasma that follows its victim
//=========================================================
class CKingpinPlasmaBall : public CBaseMonster
{
	DECLARE_CLASS( CKingpinPlasmaBall, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void Activate( void ) override;
	void Launch( CBaseEntity *pEnemy, const Vector &velocity );
	void EXPORT HuntThink( void );
	void EXPORT AnimateThink( void );
	void EXPORT BounceTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();

private:
	void Animate( void );
	void Explode( void );
	void Discard( void );

	Vector	m_vecIdeal;
	float	m_flDieTime;
	float	m_flNextTrail;
	BOOL	m_fRestartSound;	// after loading, not saved
};

LINK_ENTITY_TO_CLASS( kingpin_plasma_ball, CKingpinPlasmaBall );

BEGIN_DATADESC( CKingpinPlasmaBall )
	DEFINE_FIELD( m_vecIdeal, FIELD_VECTOR ),
	DEFINE_FIELD( m_flDieTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextTrail, FIELD_TIME ),
	DEFINE_FUNCTION( HuntThink ),
	DEFINE_FUNCTION( AnimateThink ),
	DEFINE_FUNCTION( BounceTouch ),
END_DATADESC()

void CKingpinPlasmaBall::Precache( void )
{
	PrecacheKingpinSounds();
	PrecacheVisual( VISUAL_BALL );
	PrecacheVisual( VISUAL_BALL_TRAIL );
	PrecacheVisual( VISUAL_BALL_DISK );
	PrecacheVisual( VISUAL_BALL_RING );
	PrecacheVisual( VISUAL_BALL_LIGHT );
}

void CKingpinPlasmaBall::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "kingpin_plasma_ball" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;
	ApplyVisual( this, GetVisual( VISUAL_BALL ));
	UTIL_SetSize( pev, g_vecZero, g_vecZero );

	SetThink( &CKingpinPlasmaBall::AnimateThink );
	SetNextThink( 0.1f );
}

void CKingpinPlasmaBall::Activate( void )
{
	BaseClass::Activate();
	if( GetAbsVelocity() != g_vecZero )
		m_fRestartSound = TRUE;
}

void CKingpinPlasmaBall::Launch( CBaseEntity *pEnemy, const Vector &velocity )
{
	m_hEnemy = pEnemy;
	SetAbsVelocity( velocity );
	m_flDieTime = gpGlobals->time + KINGPIN_BALL_LIFETIME;
	m_flNextTrail = 0;

	EmitSoundScript( "Kingpin.PlasmaBall.Ambience" );
	SetThink( &CKingpinPlasmaBall::HuntThink );
	SetTouch( &CKingpinPlasmaBall::BounceTouch );
	SetNextThink( 0.1f );
}

void CKingpinPlasmaBall::Animate( void )
{
	const int frames = MODEL_FRAMES( pev->modelindex );
	if( frames > 0 )
		pev->frame = ((int)pev->frame + 1 ) % frames;
	if( pev->scale < KINGPIN_BALL_SCALE )
		pev->scale += 0.1f;

	// the light goes with the ball
	SendVisualLight( GetAbsOrigin(), GetVisual( VISUAL_BALL_LIGHT ));
}

void CKingpinPlasmaBall::AnimateThink( void )
{
	SetNextThink( 0.1f );
	Animate();
}

void CKingpinPlasmaBall::HuntThink( void )
{
	if( m_fRestartSound )
	{
		EmitSoundScript( "Kingpin.PlasmaBall.Ambience" );
		m_fRestartSound = FALSE;
	}
	SetNextThink( 0.1f );

	if( !IsInWorld( ))
	{
		Discard();
		return;
	}
	if( gpGlobals->time > m_flDieTime || m_hEnemy == NULL || !m_hEnemy->IsAlive()
		|| ( m_hEnemy->Center() - GetAbsOrigin()).Length() < 96.0f )
	{
		Explode();
		return;
	}

	// speeds up towards the victim
	if( m_vecIdeal == g_vecZero )
		m_vecIdeal = GetAbsVelocity();
	if( m_vecIdeal.Length() > KINGPIN_BALL_SPEED )
		m_vecIdeal = m_vecIdeal.Normalize() * KINGPIN_BALL_SPEED;
	m_vecIdeal = m_vecIdeal + ( m_hEnemy->Center() - GetAbsOrigin()).Normalize() * 100.0f;
	SetAbsVelocity( m_vecIdeal );

	if( m_flNextTrail <= gpGlobals->time )
	{
		m_flNextTrail = gpGlobals->time + 0.5f;
		SendVisualTrail( this, 0, GetVisual( VISUAL_BALL_TRAIL ));
	}
	Animate();
}

void CKingpinPlasmaBall::BounceTouch( CBaseEntity *pOther )
{
	if( pOther->pev->takedamage && FBitSet( pOther->pev->flags, FL_CLIENT | FL_MONSTER ))
	{
		Explode();
		return;
	}

	TraceResult tr = UTIL_GetGlobalTrace();
	Vector dir = m_vecIdeal.Normalize();
	const float n = -DotProduct( tr.vecPlaneNormal, dir );
	dir = tr.vecPlaneNormal * ( 2.0f * n ) + dir;
	m_vecIdeal = dir * m_vecIdeal.Length();
}

void CKingpinPlasmaBall::Explode( void )
{
	CBaseEntity *pOwner = pev->owner ? CBaseEntity::Instance( pev->owner ) : NULL;
	const float damage = GetSkillValue( "kingpin_plasma_blast" );

	::RadiusDamage( GetAbsOrigin(), pev, pOwner ? pOwner->pev : pev, damage, KINGPIN_BALL_RADIUS,
		pOwner ? pOwner->Classify() : CLASS_NONE, DMG_SHOCK );
	SendVisualWave( GetAbsOrigin(), 600.0f, GetVisual( VISUAL_BALL_DISK ));
	SendVisualWave( GetAbsOrigin(), 750.0f, GetVisual( VISUAL_BALL_RING ));
	EmitAmbientSoundScript( GetAbsOrigin(), "Kingpin.PlasmaBall.Impact" );
	Discard();
}

void CKingpinPlasmaBall::Discard( void )
{
	SetTouch( NULL );
	StopSoundScript( "Kingpin.PlasmaBall.Ambience" );
	UTIL_Remove( this );
}

//=========================================================
// a spark of a cluster: flies out, slows down and falls
//=========================================================
class CPlasmaClusterParticle : public CBaseEntity
{
	DECLARE_CLASS( CPlasmaClusterParticle, CBaseEntity );
public:
	void Spawn( void ) override
	{
		pev->classname = MAKE_STRING( "plasma_cluster_particle" );
		pev->movetype = MOVETYPE_FLY;
		pev->solid = SOLID_NOT;
		ApplyVisual( this, GetVisual( pev->skin ? VISUAL_PARTICLE_ALT : VISUAL_PARTICLE ));
		UTIL_SetSize( pev, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ));
		pev->gravity = RANDOM_FLOAT( 0.09f, 0.11f );
	}
};

LINK_ENTITY_TO_CLASS( plasma_cluster_particle, CPlasmaClusterParticle );

//=========================================================
// cluster of lightning: swells, bursts into sparks and ties them to itself with beams that hurt
//=========================================================
class CKingpinPlasmaCluster : public CBaseEntity
{
	DECLARE_CLASS( CKingpinPlasmaCluster, CBaseEntity );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void UpdateOnRemove( void ) override;
	void EXPORT StartUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT ChargeThink( void );
	void EXPORT DisperseThink( void );
	void EXPORT FallThink( void );

	DECLARE_DATADESC();

private:
	void Start( void );
	void Burst( void );
	void BeamDamage( float damage );
	void Zap( float volume );
	void Light( void );

	float	m_flLastTime;
	float	m_flStageEnd;
	float	m_flNextFlicker;
	float	m_flNextZap;
	EHANDLE	m_hParticles[CLUSTER_PARTICLES];
	EHANDLE	m_hBeams[CLUSTER_PARTICLES];
};

LINK_ENTITY_TO_CLASS( env_plasmacluster, CKingpinPlasmaCluster );
LINK_ENTITY_TO_CLASS( kingpin_plasma_cluster, CKingpinPlasmaCluster );

BEGIN_DATADESC( CKingpinPlasmaCluster )
	DEFINE_FIELD( m_flLastTime, FIELD_TIME ),
	DEFINE_FIELD( m_flStageEnd, FIELD_TIME ),
	DEFINE_FIELD( m_flNextFlicker, FIELD_TIME ),
	DEFINE_FIELD( m_flNextZap, FIELD_TIME ),
	DEFINE_AUTO_ARRAY( m_hParticles, FIELD_EHANDLE ),
	DEFINE_AUTO_ARRAY( m_hBeams, FIELD_EHANDLE ),
	DEFINE_FUNCTION( StartUse ),
	DEFINE_FUNCTION( ChargeThink ),
	DEFINE_FUNCTION( DisperseThink ),
	DEFINE_FUNCTION( FallThink ),
END_DATADESC()

void CKingpinPlasmaCluster::Precache( void )
{
	PrecacheKingpinSounds();
	PrecacheVisual( VISUAL_CLUSTER );
	PrecacheVisual( VISUAL_LEFTOVER );
	PrecacheVisual( VISUAL_CLUSTER_BEAM );
	PrecacheVisual( VISUAL_CLUSTER_BEAM_ALT );
	PrecacheVisual( VISUAL_PARTICLE );
	PrecacheVisual( VISUAL_PARTICLE_ALT );
	PrecacheVisual( VISUAL_CLUSTER_LIGHT );
}

// with a name it waits to be triggered
void CKingpinPlasmaCluster::Spawn( void )
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	if( FStringNull( pev->targetname ))
		Start();
	else
		SetUse( &CKingpinPlasmaCluster::StartUse );
}

void CKingpinPlasmaCluster::StartUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	SetUse( NULL );
	Start();
}

void CKingpinPlasmaCluster::Start( void )
{
	pev->frame = 0;
	ApplyVisual( this, GetVisual( VISUAL_CLUSTER ));
	m_flLastTime = gpGlobals->time;
	SetThink( &CKingpinPlasmaCluster::ChargeThink );
	SetNextThink( 0.01f );
	EmitSoundScript( "Kingpin.PlasmaCluster.Start" );
}

void CKingpinPlasmaCluster::ChargeThink( void )
{
	const float last = Q_max( 1, MODEL_FRAMES( pev->modelindex ) - 1 );
	pev->frame += pev->framerate * ( gpGlobals->time - m_flLastTime );
	m_flLastTime = gpGlobals->time;
	pev->renderamt = CLUSTER_START_AMT + ( 255.0f - CLUSTER_START_AMT ) * Q_min( 1.0f, pev->frame / ( last * 0.5f ));

	if( pev->frame >= last )
		Burst();
	else
		SetNextThink( 0.1f );
}

void CKingpinPlasmaCluster::Light( void )
{
	SendVisualLight( GetAbsOrigin() - Vector( 0, 0, 32 ), GetVisual( VISUAL_CLUSTER_LIGHT ));
}

void CKingpinPlasmaCluster::Burst( void )
{
	ApplyVisual( this, GetVisual( VISUAL_LEFTOVER ));
	pev->frame = 0;

	float theta = 0.0f;
	for( int i = 0; i < CLUSTER_PARTICLES; i++ )
	{
		theta += 2.0f * (float)M_PI / CLUSTER_PARTICLES;

		CPlasmaClusterParticle *pParticle = GetClassPtr((CPlasmaClusterParticle *)NULL );
		pParticle->pev->skin = i % 2;
		pParticle->SetAbsOrigin( GetAbsOrigin( ));
		pParticle->Spawn();
		m_hParticles[i] = pParticle;

		const float phi = RANDOM_FLOAT( 0.0f, (float)M_PI * 0.5f );
		Vector velocity = Vector( cos( theta ) * sin( phi ), sin( theta ) * sin( phi ), cos( phi )) * CLUSTER_SPEED;
		velocity.z *= 0.5f;
		pParticle->SetAbsVelocity( velocity );

		CBeam *pBeam = CreateBeamFromVisual( GetVisual( i % 2 ? VISUAL_CLUSTER_BEAM_ALT : VISUAL_CLUSTER_BEAM ));
		if( pBeam )
		{
			pBeam->EntsInit( entindex(), pParticle->entindex( ));
			// gone even if it was left behind on a change of level
			pBeam->LiveForTime( CLUSTER_DISPERSE_TIME + CLUSTER_FALL_TIME + 0.5f );
			m_hBeams[i] = pBeam;
		}
	}

	m_flStageEnd = gpGlobals->time + CLUSTER_DISPERSE_TIME;
	Light();
	SetThink( &CKingpinPlasmaCluster::DisperseThink );
	SetNextThink( 0.05f );
	EmitSoundScript( "Kingpin.PlasmaCluster.Burst" );
}

void CKingpinPlasmaCluster::Zap( float volume )
{
	if( m_flNextZap > gpGlobals->time )
		return;
	m_flNextZap = gpGlobals->time + 0.5f;
	sound_modifier_t modifier;
	modifier.volumeScale = volume;
	EmitSoundScript( "Kingpin.PlasmaCluster.Zap", modifier );
}

void CKingpinPlasmaCluster::BeamDamage( float damage )
{
	CBaseEntity *pOwner = pev->owner ? CBaseEntity::Instance( pev->owner ) : NULL;
	entvars_t *pevAttacker = pOwner ? pOwner->pev : pev;

	ClearMultiDamage();
	for( int i = 0; i < CLUSTER_PARTICLES; i++ )
	{
		CBaseEntity *pParticle = m_hParticles[i];
		CBaseEntity *pBeam = m_hBeams[i];
		if( !pParticle || !pBeam || pBeam->pev->renderamt <= 0 )
			continue;

		TraceResult tr;
		UTIL_TraceHull( GetAbsOrigin(), pParticle->GetAbsOrigin(), dont_ignore_monsters, head_hull, ENT( pevAttacker ), &tr );
		if( tr.flFraction == 1.0f || !tr.pHit )
			continue;

		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		if( !pHit || !pHit->MyMonsterPointer() || !pHit->IsAlive( ))
			continue;

		// a dimmed beam hurts less
		const float hurt = ceil( damage * pBeam->pev->renderamt / CLUSTER_BEAM_AMT );
		if( hurt < 2.0f )
			continue;

		pHit->TraceAttack( pevAttacker, hurt, ( tr.vecEndPos - GetAbsOrigin()).Normalize(), &tr, DMG_SHOCK );
		Zap( 1.0f );
	}
	ApplyMultiDamage( pev, pevAttacker );
}

void CKingpinPlasmaCluster::DisperseThink( void )
{
	SetNextThink( 0.1f );
	const bool over = m_flStageEnd <= gpGlobals->time;

	for( int i = 0; i < CLUSTER_PARTICLES; i++ )
	{
		CBaseEntity *pParticle = m_hParticles[i];
		if( !pParticle )
			continue;

		Vector velocity = pParticle->GetAbsVelocity();
		if( pParticle->pev->movetype == MOVETYPE_FLY )
		{
			velocity = velocity - velocity.Normalize() * CLUSTER_SPEED_STEP;
			if( velocity.Length() >= CLUSTER_SPEED_STEP && !over )
			{
				pParticle->SetAbsVelocity( velocity );
				continue;
			}
		}
		else if( !over )
		{
			continue;
		}
		pParticle->SetAbsVelocity( g_vecZero );
		pParticle->pev->movetype = MOVETYPE_TOSS;
	}

	if( !over )
	{
		BeamDamage( GetSkillValue( "kingpin_lightning" ));
		return;
	}

	// sinks slowly and fades
	pev->movetype = MOVETYPE_TOSS;
	pev->gravity = 0.01f;
	Light();
	m_flStageEnd = gpGlobals->time + CLUSTER_FALL_TIME;
	SetThink( &CKingpinPlasmaCluster::FallThink );
	SetNextThink( 0.01f );
}

void CKingpinPlasmaCluster::FallThink( void )
{
	const float left = ( m_flStageEnd - gpGlobals->time ) / CLUSTER_FALL_TIME;
	if( left <= 0.0f )
	{
		UTIL_Remove( this );
		return;
	}
	SetNextThink( 0.05f );
	pev->renderamt = left * 255.0f;

	for( int i = 0; i < CLUSTER_PARTICLES; i++ )
	{
		if( m_hParticles[i] != NULL )
			m_hParticles[i]->pev->renderamt = left * 220.0f;
		if( m_hBeams[i] != NULL && m_hBeams[i]->pev->renderamt > 0 )
			m_hBeams[i]->pev->renderamt = left * CLUSTER_BEAM_AMT;
	}

	// the beams go out one after another
	if( m_flNextFlicker < gpGlobals->time && left > 0.2f )
	{
		m_flNextFlicker = gpGlobals->time + 0.3f;
		for( int i = 0; i < 2; i++ )
		{
			const int index = RANDOM_LONG( 0, CLUSTER_PARTICLES - 1 );
			if( m_hBeams[index] != NULL )
				m_hBeams[index]->pev->renderamt = 0;
		}
		Zap( left );
	}

	BeamDamage( GetSkillValue( "kingpin_lightning" ) * 0.5f );
}

void CKingpinPlasmaCluster::UpdateOnRemove( void )
{
	for( int i = 0; i < CLUSTER_PARTICLES; i++ )
	{
		if( m_hParticles[i] != NULL )
			UTIL_Remove( m_hParticles[i] );
		if( m_hBeams[i] != NULL )
			UTIL_Remove( m_hBeams[i] );
		m_hParticles[i] = NULL;
		m_hBeams[i] = NULL;
	}
	BaseClass::UpdateOnRemove();
}

//=========================================================
// the monster
//=========================================================
enum
{
	SCHED_KINGPIN_TELEPORT = LAST_COMMON_SCHEDULE + 1,
};

enum
{
	TASK_KINGPIN_TELEPORT = LAST_COMMON_TASK + 1,
};

class CKingpin : public CBaseMonster
{
	DECLARE_CLASS( CKingpin, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_GARGANTUA; }
	void SetYawSpeed( void ) override { pev->yaw_speed = 140; }
	void SetObjectCollisionBox( void ) override
	{
		pev->absmin = GetAbsOrigin() + Vector( -24, -24, 0 );
		pev->absmax = GetAbsOrigin() + Vector( 24, 24, 96 );
	}

	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;
	void BecomeDead( void ) override;
	void UpdateOnRemove( void ) override;

	BOOL CheckRangeAttack1( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckRangeAttack2( float flDot, float flDist ) override
	{
		return m_flNextBall <= gpGlobals->time && BaseClass::CheckRangeAttack2( flDot, flDist );
	}

	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	void PrescheduleThink( void ) override;

	void IdleSound( void ) override { EmitSoundScript( "Kingpin.Idle" ); }
	void AlertSound( void ) override { EmitSoundScript( "Kingpin.Alert" ); }
	void DeathSound( void ) override { EmitSoundScript( "Kingpin.Die" ); }
	void PainSound( void ) override
	{
		if( RANDOM_LONG( 0, 2 ) == 0 )
			EmitSoundScript( "Kingpin.Pain" );
	}

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	float MaxShield( void ) const { return GetSkillValue( "kingpin_shield" ); }
	void UpdateShield( void );
	void UpdateGlows( void );
	void ClearGlows( void );
	void ClearBall( void );
	Vector BallPosition( void );
	void Swipe( float punchRoll, float knockRight );
	void TryCluster( const Vector &pos );
	bool CanTeleport( void ) { return m_flNextTeleport <= gpGlobals->time && !FStringNull( m_iszTeleportTarget ); }
	void Teleport( void );
	void EndTeleport( void );
	void DeathBeams( const visual_default_t &look );
	void Burst( void );

	float		m_flNextBall;
	float		m_flNextCluster;
	float		m_flNextTeleport;
	float		m_flTeleportDone;
	float		m_flDeathTime;
	float		m_flShieldRecharge;
	float		m_flShieldReserve;
	float		m_flShieldGlowEnd;
	string_t	m_iszTeleportTarget;
	BOOL		m_fTeleporting;
	BOOL		m_fSecondChance;
	EHANDLE		m_hBall;
	EHANDLE		m_hGlows[KINGPIN_GLOWS];
	int		m_iFunnelSprite;
};

LINK_ENTITY_TO_CLASS( monster_kingpin, CKingpin );

BEGIN_DATADESC( CKingpin )
	DEFINE_FIELD( m_flNextBall, FIELD_TIME ),
	DEFINE_FIELD( m_flNextCluster, FIELD_TIME ),
	DEFINE_FIELD( m_flNextTeleport, FIELD_TIME ),
	DEFINE_FIELD( m_flTeleportDone, FIELD_TIME ),
	DEFINE_FIELD( m_flDeathTime, FIELD_TIME ),
	DEFINE_FIELD( m_flShieldRecharge, FIELD_TIME ),
	DEFINE_FIELD( m_flShieldReserve, FIELD_FLOAT ),
	DEFINE_FIELD( m_flShieldGlowEnd, FIELD_TIME ),
	DEFINE_FIELD( m_iszTeleportTarget, FIELD_STRING ),
	DEFINE_FIELD( m_fTeleporting, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fSecondChance, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hBall, FIELD_EHANDLE ),
	DEFINE_AUTO_ARRAY( m_hGlows, FIELD_EHANDLE ),
END_DATADESC()

static Task_t tlKingpinTeleport[] =
{
	{ TASK_STOP_MOVING, 0 },
	{ TASK_KINGPIN_TELEPORT, 0 },
	{ TASK_SET_ACTIVITY, (float)ACT_IDLE },
};
static Schedule_t slKingpinTeleport[] =
{
	{ tlKingpinTeleport, ARRAYSIZE( tlKingpinTeleport ), 0, 0, "KingpinTeleport" },
};

static Task_t tlKingpinBall[] =
{
	{ TASK_STOP_MOVING, 0 },
	{ TASK_FACE_ENEMY, 0 },
	{ TASK_RANGE_ATTACK2, 0 },
};
static Schedule_t slKingpinBall[] =
{
	{ tlKingpinBall, ARRAYSIZE( tlKingpinBall ),
	bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE, 0, "KingpinRangeAttack" },
};

DEFINE_CUSTOM_SCHEDULES( CKingpin )
{
	slKingpinTeleport,
	slKingpinBall,
}; IMPLEMENT_CUSTOM_SCHEDULES( CKingpin, CBaseMonster );

void CKingpin::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "teleport_target" ))
	{
		m_iszTeleportTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "second_chance" ))
	{
		m_fSecondChance = Q_atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
	}
	else
	{
		BaseClass::KeyValue( pkvd );
	}
}

void CKingpin::Spawn( void )
{
	Precache();

	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/kingpin.mdl" );
	UTIL_SetSize( pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	if( !pev->health )
		pev->health = GetSkillValue( "kingpin_health" );
	m_flFieldOfView = VIEW_FIELD_FULL;
	m_MonsterState = MONSTERSTATE_NONE;
	m_afCapability = bits_CAP_DOORS_GROUP;

	// the shield: what it holds and how much it can fill up again
	pev->armorvalue = MaxShield();
	m_flShieldReserve = MaxShield();

	for( int i = 0; i < KINGPIN_GLOWS; i++ )
	{
		CSprite *pGlow = CreateSpriteFromVisual( GetVisual( VISUAL_GLOW ), GetAbsOrigin( ));
		if( pGlow )
		{
			pGlow->SetBrightness( 0 );
			pGlow->SetAttachment( edict(), i + 1 );
		}
		m_hGlows[i] = pGlow;
	}

	MonsterInit();
}

void CKingpin::Precache( void )
{
	PRECACHE_MODEL( pev->model ? (char *)STRING( pev->model ) : "models/kingpin.mdl" );
	PrecacheKingpinSounds();
	PRECACHE_SOUND( "kingpin/kingpin_moveslow.wav" );
	PRECACHE_SOUND( "kingpin/kingpin_move.wav" );

	const visual_default_t *looks[] =
	{
		&VISUAL_GLOW, &VISUAL_TELEPORT, &VISUAL_TELEPORT_BEAM, &VISUAL_ESCAPE, &VISUAL_ESCAPE_END, &VISUAL_DEATH_BEAM,
		&VISUAL_DEATH_END_BEAM, &VISUAL_ESCAPE_BEAM, &VISUAL_ESCAPE_END_BEAM, &VISUAL_ESCAPE_WAVE, &VISUAL_ATTACK_BEAM,
	};
	for( const visual_default_t *look : looks )
		PrecacheVisual( *look );

	m_iFunnelSprite = PRECACHE_MODEL( "sprites/redflare2.spr" );
	UTIL_PrecacheOther( "kingpin_plasma_ball" );
	UTIL_PrecacheOther( "kingpin_plasma_cluster" );
}

void CKingpin::Swipe( float punchRoll, float knockRight )
{
	CBaseEntity *pHurt = CheckTraceHullAttack( 70, (int)GetSkillValue( "kingpin_melee" ), DMG_SLASH );
	if( !pHurt )
	{
		EmitSoundScript( "Kingpin.AttackMiss" );
		return;
	}

	EmitSoundScript( "Kingpin.AttackHit" );
	if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
	{
		UTIL_MakeVectors( GetAbsAngles( ));
		pHurt->pev->punchangle.x = 5;
		pHurt->pev->punchangle.z = punchRoll;
		pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_right * knockRight );
	}
}

Vector CKingpin::BallPosition( void )
{
	Vector pos, angles;
	GetAttachment( 0, pos, angles );
	UTIL_MakeVectors( GetAbsAngles( ));
	pos.z -= 16;
	return pos + gpGlobals->v_forward * 16;
}

void CKingpin::ClearBall( void )
{
	if( m_hBall != NULL )
		UTIL_Remove( m_hBall );
	m_hBall = NULL;
}

void CKingpin::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case KINGPIN_AE_LEFT:
		Swipe( 18, 100 );
		break;
	case KINGPIN_AE_RIGHT:
		Swipe( -18, -100 );
		break;
	case KINGPIN_AE_BALL_START:
		ClearBall();
		m_hBall = CBaseEntity::Create( "kingpin_plasma_ball", BallPosition(), GetAbsAngles(), edict( ));
		break;
	case KINGPIN_AE_BALL_LAUNCH:
		if( m_hBall != NULL )
		{
			CKingpinPlasmaBall *pBall = static_cast<CKingpinPlasmaBall *>( (CBaseEntity *)m_hBall );
			UTIL_MakeVectors( GetAbsAngles( ));
			pBall->Launch( m_hEnemy, gpGlobals->v_forward * 32.0f );
			m_hBall = NULL;
			m_flNextBall = gpGlobals->time + KINGPIN_BALL_DELAY;
		}
		break;
	case 5: // end of the throw
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

void CKingpin::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if( m_fTeleporting || !pev->takedamage )
		return;

	// the head is not as weak as the one of a human
	if( ptr->iHitgroup == HITGROUP_HEAD )
	{
		flDamage *= Q_min( (float)GetSkillValue( "monster_head" ), 1.25f );
		ptr->iHitgroup = HITGROUP_GENERIC;
	}

	if( pev->armorvalue > 0 )
	{
		// no blood while the shield holds
		if( RANDOM_LONG( 0, 2 ) == 0 )
			UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 0.5f, 1.0f ));
		AddMultiDamage( pevAttacker, this, flDamage, bitsDamageType );
		return;
	}

	BaseClass::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

int CKingpin::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( m_fTeleporting )
		return 0;

	if( pev->deadflag == DEAD_NO && pev->armorvalue > 0 )
	{
		const float absorbed = Q_min( pev->armorvalue, flDamage );
		pev->armorvalue -= absorbed;
		flDamage -= absorbed;
		m_flShieldRecharge = gpGlobals->time + 3.0f;

		// glows while it holds, dimmer the weaker it is
		const float share = bound( 0.4f, pev->armorvalue / Q_max( 1.0f, MaxShield( )), 1.0f );
		if( pev->armorvalue > 0 )
		{
			pev->renderfx = kRenderFxGlowShell;
			pev->rendercolor = Vector( 255, 170, 255 ) * share;
			pev->renderamt = 10;
			m_flShieldGlowEnd = gpGlobals->time + 0.5f;
		}
	}

	return BaseClass::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CKingpin::UpdateShield( void )
{
	if( m_flShieldGlowEnd != 0 && m_flShieldGlowEnd <= gpGlobals->time )
	{
		m_flShieldGlowEnd = 0;
		pev->renderfx = kRenderFxNone;
		pev->rendercolor = g_vecZero;
		pev->renderamt = 0;
	}

	if( m_flShieldReserve <= 0 || pev->armorvalue >= MaxShield() || m_flShieldRecharge > gpGlobals->time )
		return;

	const float value = Q_min( Q_min( 5.0f, m_flShieldReserve ), MaxShield() - pev->armorvalue );
	pev->armorvalue += value;
	m_flShieldReserve -= value;
	m_flShieldRecharge = gpGlobals->time + 0.5f;
}

// the eyes shine the brighter the more it is up to
void CKingpin::UpdateGlows( void )
{
	float target = 0;
	if( !m_fTeleporting )
	{
		if( m_IdealMonsterState == MONSTERSTATE_COMBAT )
			target = HasConditions( bits_COND_SEE_ENEMY ) ? KINGPIN_GLOW_ALPHA : KINGPIN_GLOW_ALPHA / 4;
		else if( m_IdealMonsterState == MONSTERSTATE_ALERT || m_IdealMonsterState == MONSTERSTATE_HUNT )
			target = KINGPIN_GLOW_ALPHA / 6;
	}

	for( EHANDLE &glow : m_hGlows )
	{
		if( glow != NULL )
			glow->pev->renderamt = UTIL_Approach( target, glow->pev->renderamt, KINGPIN_GLOW_ALPHA / 10 + 1 );
	}
}

void CKingpin::ClearGlows( void )
{
	for( EHANDLE &glow : m_hGlows )
	{
		if( glow != NULL )
			UTIL_Remove( glow );
		glow = NULL;
	}
}

void CKingpin::TryCluster( const Vector &pos )
{
	m_flNextCluster = gpGlobals->time + 0.5f;

	const Vector eyes = EyePosition();
	TraceResult tr;
	UTIL_TraceHull( eyes, pos + ( pos - eyes ).Normalize() * 32.0f, ignore_monsters, head_hull, edict(), &tr );
	if( tr.flFraction != 1.0f )
		return;
	UTIL_TraceHull( pos, pos + Vector( 0, 0, 32 ), ignore_monsters, head_hull, edict(), &tr );
	if( tr.flFraction != 1.0f )
		return;

	CBaseEntity::Create( "kingpin_plasma_cluster", pos, g_vecZero, edict( ));
	m_flNextCluster = gpGlobals->time + KINGPIN_CLUSTER_DELAY;
	EmitSoundScript( "Kingpin.PlasmaClusterAttack" );
	KingpinBeam( this, BallPosition(), pos, VISUAL_ATTACK_BEAM );
}

void CKingpin::PrescheduleThink( void )
{
	UpdateGlows();

	if( m_fTeleporting && m_pSchedule != slKingpinTeleport )
		EndTeleport();

	if( IsMoving( ))
		ClearBall();
	if( m_hBall != NULL )
		m_hBall->SetAbsOrigin( BallPosition( ));

	if( IsAlive( ))
	{
		UpdateShield();

		// flees once when it is badly hurt and fills its shield up again
		if( !m_fTeleporting && m_fSecondChance && pev->health <= pev->max_health * 0.5f
			&& pev->armorvalue <= MaxShield() * 0.25f && CanTeleport( ))
		{
			m_fSecondChance = FALSE;
			pev->armorvalue = MaxShield();
			ChangeSchedule( GetScheduleOfType( SCHED_KINGPIN_TELEPORT ));
		}
		else if( m_flNextCluster <= gpGlobals->time && m_hEnemy != NULL )
		{
			Vector lead = m_hEnemy->GetAbsVelocity() * 0.75f;
			lead.z = 0;
			if(( m_hEnemy->GetAbsOrigin() + lead - GetAbsOrigin()).Length() < KINGPIN_CLUSTER_DISTANCE )
				TryCluster( m_hEnemy->EyePosition() + lead + Vector( 0, 0, 32 ));
		}
	}

	BaseClass::PrescheduleThink();
}

Schedule_t *CKingpin::GetSchedule( void )
{
	if( HearsDanger( ))
		return GetScheduleOfType( CanTeleport() ? SCHED_KINGPIN_TELEPORT : SCHED_TAKE_COVER_FROM_BEST_SOUND );
	return BaseClass::GetSchedule();
}

Schedule_t *CKingpin::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_RANGE_ATTACK2:
		return slKingpinBall;
	case SCHED_KINGPIN_TELEPORT:
		return slKingpinTeleport;
	case SCHED_CHASE_ENEMY_FAILED:
		if( CanTeleport( ))
			return slKingpinTeleport;
		break;
	}
	return BaseClass::GetScheduleOfType( Type );
}

void CKingpin::StartTask( Task_t *pTask )
{
	ClearBall();

	if( pTask->iTask == TASK_KINGPIN_TELEPORT )
	{
		m_IdealActivity = ACT_DIESIMPLE;
		m_fTeleporting = TRUE;
		m_flNextTeleport = gpGlobals->time + KINGPIN_TELEPORT_INTERVAL;
		m_flTeleportDone = gpGlobals->time + KINGPIN_TELEPORT_DELAY;
		m_flShieldGlowEnd = 0;

		pev->rendermode = kRenderTransAdd;
		pev->renderfx = kRenderFxPulseFastWide;
		pev->renderamt = 225;

		if( KingpinFlash( this, Center() + Vector( 0, 0, pev->size.z * 0.5f ), VISUAL_TELEPORT ))
			EmitSoundScript( "Kingpin.TeleportEnter" );
		return;
	}

	if( pTask->iTask == TASK_DIE )
	{
		if( FBitSet( pev->spawnflags, SF_KINGPIN_ESCAPE ))
		{
			DeathBeams( VISUAL_ESCAPE_BEAM );
			if( KingpinFlash( this, Center() + Vector( 0, 0, pev->size.z * 0.5f ), VISUAL_ESCAPE ))
				EmitSoundScript( "Kingpin.Escape" );
		}
		else
		{
			DeathBeams( VISUAL_DEATH_BEAM );
		}
		m_flDeathTime = gpGlobals->time + 2.0f;
	}

	BaseClass::StartTask( pTask );
}

void CKingpin::EndTeleport( void )
{
	m_fTeleporting = FALSE;
	pev->rendermode = kRenderNormal;
	pev->renderfx = kRenderFxNone;
	pev->renderamt = 0;
	pev->rendercolor = g_vecZero;
}

// goes to the free spot that is closest to the enemy
void CKingpin::Teleport( void )
{
	CBaseEntity *pEntity = NULL;
	CBaseEntity *pBest = NULL;
	float bestDistance = 1e9f;

	while(( pEntity = UTIL_FindEntityByTargetname( pEntity, STRING( m_iszTeleportTarget ))) != NULL )
	{
		const float own = ( GetAbsOrigin() - pEntity->GetAbsOrigin()).Length();
		if( own < 192.0f )
			continue;

		TraceResult tr;
		const Vector spot = pEntity->GetAbsOrigin() + Vector( 0, 0, pev->size.z * 0.5f );
		UTIL_TraceHull( spot, spot + Vector( 0, 0, 1 ), dont_ignore_monsters, human_hull, edict(), &tr );
		if( tr.fStartSolid || tr.fAllSolid )
			continue;

		const float distance = m_hEnemy != NULL ? ( m_hEnemy->GetAbsOrigin() - pEntity->GetAbsOrigin()).Length() : own;
		if( distance < bestDistance )
		{
			pBest = pEntity;
			bestDistance = distance;
		}
	}

	if( !pBest )
	{
		ALERT( at_aiconsole, "%s: no free spot to teleport to\n", STRING( pev->classname ));
		TaskFail();
		return;
	}

	const Vector start = Center() + Vector( 0, 0, pev->size.z * 0.25f );
	ClearBits( pev->flags, FL_ONGROUND );
	pev->effects |= EF_NOINTERP;
	UTIL_SetOrigin( this, pBest->GetAbsOrigin() + Vector( 0, 0, 1 ));
	if( m_hEnemy != NULL )
	{
		Vector angles = GetAbsAngles();
		angles.y = pev->ideal_yaw = UTIL_VecToYaw( m_hEnemy->GetAbsOrigin() - GetAbsOrigin( ));
		SetAbsAngles( angles );
	}

	KingpinBeam( this, start, Center() + Vector( 0, 0, pev->size.z * 0.25f ), VISUAL_TELEPORT_BEAM );
	if( KingpinFlash( this, Center() + Vector( 0, 0, pev->size.z * 0.25f ), VISUAL_TELEPORT ))
		EmitSoundScript( "Kingpin.TeleportExit" );
	UTIL_ScreenShake( GetAbsOrigin(), 6.0f, 50.0f, 1.0f, 400 );

	m_flNextBall = Q_max( gpGlobals->time + 0.5f, m_flNextBall );
	m_flNextCluster = Q_max( gpGlobals->time + 0.5f, m_flNextCluster );
	TaskComplete();
}

void CKingpin::DeathBeams( const visual_default_t &look )
{
	const Vector origin = Center() + Vector( 0, 0, pev->size.z * 0.5f );
	int drawn = 0;

	for( int i = 0; i < 24 && drawn < 8; i++ )
	{
		const Vector dir = Vector( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 )).Normalize();
		TraceResult tr;
		UTIL_TraceLine( origin, origin + dir * 1024.0f, ignore_monsters, edict(), &tr );
		if( tr.flFraction == 1.0f )
			continue;
		KingpinBeam( this, origin, tr.vecEndPos, look );
		drawn++;
	}
}

// the end: bursts into pieces or leaves through a portal
void CKingpin::Burst( void )
{
	const Vector center = Center();
	const float damage = GetSkillValue( "kingpin_plasma_blast" );
	StopAnimation();

	if( !FBitSet( pev->spawnflags, SF_KINGPIN_ESCAPE ))
	{
		DeathBeams( VISUAL_DEATH_END_BEAM );
		g_vecAttackDir = Vector( 0, 0, -1 );
		::RadiusDamage( GetAbsOrigin(), pev, pev, damage, damage * 2.5f, Classify(), DMG_SHOCK );
		GibMonster();
		return;
	}

	DeathBeams( VISUAL_ESCAPE_END_BEAM );
	if( KingpinFlash( this, center + Vector( 0, 0, pev->size.z * 0.5f ), VISUAL_ESCAPE_END ))
		EmitSoundScript( "Kingpin.EscapeEnd" );
	::RadiusDamage( GetAbsOrigin(), pev, pev, damage * 0.5f, damage * 1.25f, Classify(), DMG_SHOCK );
	UTIL_ScreenFadeAll( Vector( 85, 255, 127 ), 2.0f, 0.0f, 200, FFADE_IN );
	SendVisualWave( center, 1500.0f, GetVisual( VISUAL_ESCAPE_WAVE ));

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_LARGEFUNNEL );
		WRITE_COORD( center.x );
		WRITE_COORD( center.y );
		WRITE_COORD( center.z );
		WRITE_SHORT( m_iFunnelSprite );
		WRITE_SHORT( 1 );
	MESSAGE_END();

	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( 0.01f );
}

void CKingpin::RunTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_KINGPIN_TELEPORT )
	{
		if( gpGlobals->time >= m_flTeleportDone )
		{
			m_IdealActivity = ACT_IDLE;
			EndTeleport();
			Teleport();
		}
		return;
	}

	if( pTask->iTask == TASK_DIE )
	{
		pev->framerate = 0.5f;
		if( gpGlobals->time > m_flDeathTime )
		{
			Burst();
			return;
		}
	}

	BaseClass::RunTask( pTask );
}

// never gibs at once, the death is shown first
void CKingpin::Killed( entvars_t *pevAttacker, int iGib )
{
	ClearBall();
	ClearGlows();
	m_flShieldGlowEnd = 0;
	EndTeleport();
	BaseClass::Killed( pevAttacker, GIB_NEVER );
}

void CKingpin::BecomeDead( void )
{
	pev->takedamage = DAMAGE_NO;
	pev->movetype = MOVETYPE_TOSS;
}

void CKingpin::UpdateOnRemove( void )
{
	ClearBall();
	ClearGlows();
	BaseClass::UpdateOnRemove();
}
