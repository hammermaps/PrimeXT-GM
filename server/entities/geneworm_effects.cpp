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
#include "geneworm_effects.h"
#include "monsters.h"
#include "beam.h"
#include "entity_sounds.h"
#include "entity_templates.h"
#include "skill_values.h"
#include "trigger_hurt.h"
#include "visuals.h"
#include "weapons.h"

constexpr int MAX_BEAMS = 8;
constexpr float FLIGHT_TIME = 2.0f;
constexpr float WARP_TIME = 2.0f;

static const sound_script_default_t SOUND_SPAWN = { "GeneWorm.Spawn", CHAN_WEAPON, { "debris/beamstart2.wav" } };
static const char *const SOUND_ATTACK_HIT = "GeneWorm.AttackHit";

static const visual_default_t VISUAL_CLOUD = visual_default_t( "GeneWorm.Cloud" ).Model( "sprites/ballsmoke.spr" ).RenderMode( kRenderGlow )
	.Color( 0, 255, 0 ).Alpha( 255 ).RenderFx( kRenderFxNoDissipation ).Framerate( 10.0f ).Scale( 0.5f );
static const visual_default_t VISUAL_GLOW = visual_default_t( "GeneWorm.SpawnGlow" ).Model( "sprites/boss_glow.spr" ).RenderMode( kRenderTransAdd )
	.Color( 255, 255, 255 ).Alpha( 255 ).RenderFx( kRenderFxNoDissipation ).Scale( 0.95f ).Framerate( 10.0f );
static const visual_default_t VISUAL_GLOW_LIGHT = visual_default_t( "GeneWorm.SpawnGlowLight" ).Color( 207, 0, 214 ).Radius( 96.0f ).Life( 0.1f );
static const visual_default_t VISUAL_PORTAL = visual_default_t( "GeneWorm.SpawnTeleSprite" ).Model( "sprites/tele1.spr" );
static const visual_default_t VISUAL_PORTAL_LIGHT = visual_default_t( "GeneWorm.SpawnTeleLight" ).Color( 207, 214, 0 ).Radius( 96.0f ).Life( 0.1f );
static const visual_default_t VISUAL_BEAM = visual_default_t( "GeneWorm.SpawnTeleBeam" ).Model( "sprites/lgtning.spr" )
	.Color( 255, 255, 0 ).Alpha( 192 ).Beam( 30, 80 );
static const visual_default_t VISUAL_HIT_BEAM = visual_default_t( "GeneWorm.SpawnTeleBeamHit" ).Model( "sprites/lgtning.spr" )
	.Color( 255, 255, 0 ).Alpha( 255 ).Beam( 30, 20 );

static void AdvanceSprite( CBaseEntity *entity, float &lastTime )
{
	const int frames = MODEL_FRAMES( entity->pev->modelindex );
	entity->pev->frame += ( gpGlobals->time - lastTime ) * entity->pev->framerate;
	if( frames > 0 )
		entity->pev->frame = fmod( entity->pev->frame, (float)frames );
	lastTime = gpGlobals->time;
}

LINK_ENTITY_TO_CLASS( env_genewormcloud, CGeneWormCloud );

BEGIN_DATADESC( CGeneWormCloud )
	DEFINE_FIELD( m_flFade, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLastFrameTime, FIELD_TIME ),
	DEFINE_FUNCTION( CloudThink ),
	DEFINE_FUNCTION( CloudTouch ),
END_DATADESC()

void CGeneWormCloud::Precache( void )
{
	PrecacheVisual( VISUAL_CLOUD );
}

void CGeneWormCloud::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "env_genewormcloud" );
	pev->solid = SOLID_BBOX;
	pev->movetype = MOVETYPE_FLY;
	ApplyVisual( this, GetVisual( VISUAL_CLOUD ));
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	RelinkEntity( TRUE );

	m_flFade = pev->renderamt / 36.0f;
	m_flLastFrameTime = gpGlobals->time;
	SetThink( &CGeneWormCloud::CloudThink );
	SetTouch( &CGeneWormCloud::CloudTouch );
	SetNextThink( 0.1f );
}

CGeneWormCloud *CGeneWormCloud::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity )
{
	CGeneWormCloud *cloud = GetClassPtr( (CGeneWormCloud *)NULL );
	EntityTemplates_Inherit( cloud, owner );
	cloud->pev->owner = owner->edict();
	cloud->Spawn();
	UTIL_SetOrigin( cloud, origin );
	cloud->SetAbsAngles( angles );
	cloud->SetAbsVelocity( velocity );
	return cloud;
}

void CGeneWormCloud::CloudThink( void )
{
	AdvanceSprite( this, m_flLastFrameTime );
	pev->scale += 0.0714f;
	pev->renderamt -= m_flFade;
	if( pev->renderamt < 1.0f )
	{
		UTIL_Remove( this );
		return;
	}
	SetNextThink( 0.1f );
}

void CGeneWormCloud::CloudTouch( CBaseEntity *pOther )
{
	CBaseEntity *owner = pev->owner ? CBaseEntity::Instance( pev->owner ) : NULL;
	if( pOther->pev->modelindex == pev->modelindex || ( owner && pOther->pev->modelindex == owner->pev->modelindex ))
		return;
	if( pOther->pev->takedamage )
		pOther->TakeDamage( pev, owner ? owner->pev : pev, pev->dmg > 0.0f ? pev->dmg : SkillValue( "geneworm_dmg_spit" ), DMG_ACID );
	SetTouch( NULL );
	UTIL_Remove( this );
}

LINK_ENTITY_TO_CLASS( env_genewormspawn, CGeneWormSpawn );

BEGIN_DATADESC( CGeneWormSpawn )
	DEFINE_FIELD( m_iState, FIELD_INTEGER ),
	DEFINE_FIELD( m_iBeams, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextStateTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastFrameTime, FIELD_TIME ),
	DEFINE_FIELD( m_hWorm, FIELD_EHANDLE ),
	DEFINE_FUNCTION( PortalThink ),
END_DATADESC()

void CGeneWormSpawn::Precache( void )
{
	for( const visual_default_t *visual : { &VISUAL_GLOW, &VISUAL_GLOW_LIGHT, &VISUAL_PORTAL, &VISUAL_PORTAL_LIGHT, &VISUAL_BEAM, &VISUAL_HIT_BEAM } )
		PrecacheVisual( *visual );
	PrecacheSoundScript( SOUND_SPAWN );
	UTIL_PrecacheOther( "monster_shocktrooper" );
}

void CGeneWormSpawn::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "env_genewormspawn" );
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	ApplyVisual( this, GetVisual( VISUAL_GLOW ));
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	m_flLastFrameTime = gpGlobals->time;
	SetThink( &CGeneWormSpawn::PortalThink );
	SetNextThink( 0.1f );
}

CGeneWormSpawn *CGeneWormSpawn::Glow( CBaseEntity *worm, const Vector &origin )
{
	CGeneWormSpawn *glow = GetClassPtr( (CGeneWormSpawn *)NULL );
	EntityTemplates_Inherit( glow, worm );
	glow->m_hWorm = worm;
	glow->Spawn();
	UTIL_SetOrigin( glow, origin );
	return glow;
}

void CGeneWormSpawn::Launch( const Vector &origin, const Vector &velocity )
{
	ApplyVisual( this, GetVisual( VISUAL_PORTAL ));
	pev->frame = 0;
	pev->movetype = MOVETYPE_FLY;
	if( m_hWorm != NULL )
		SetAbsAngles( m_hWorm->GetAbsAngles( ));
	UTIL_SetOrigin( this, origin );
	SetAbsVelocity( velocity );
	m_iState = STATE_FLIES;
	m_flNextStateTime = gpGlobals->time + FLIGHT_TIME;
}

void CGeneWormSpawn::PortalThink( void )
{
	SetNextThink( 0.1f );
	AdvanceSprite( this, m_flLastFrameTime );
	SendVisualLight( GetAbsOrigin(), GetVisual( m_iState == STATE_GLOWS ? VISUAL_GLOW_LIGHT : VISUAL_PORTAL_LIGHT ));

	switch( m_iState )
	{
	case STATE_FLIES:
		pev->scale += 0.1f;
		if( gpGlobals->time > m_flNextStateTime )
		{
			SetAbsVelocity( g_vecZero );
			EmitSoundScript( SOUND_SPAWN.name );
			m_iState = STATE_WARPS;
			m_flNextStateTime = gpGlobals->time + WARP_TIME;
		}
		break;
	case STATE_WARPS:
		if( gpGlobals->time > m_flNextStateTime )
		{
			DropTrooper();
			m_iState = STATE_SHRINKS;
			break;
		}
		::RadiusDamage( GetAbsOrigin(), pev, pev, 1000.0f, 128.0f, CLASS_NONE, DMG_SHOCK | DMG_ALWAYSGIB );
		CreateBeam( 1.0f );
		CreateBeam( -1.0f );
		break;
	case STATE_SHRINKS:
		pev->scale -= 0.075f;
		if( pev->scale < 0.1f )
			UTIL_Remove( this );
		break;
	default:
		break;
	}
}

// to the closest of three points on this side
void CGeneWormSpawn::CreateBeam( float side )
{
	if( m_iBeams >= MAX_BEAMS )
		return;

	Vector forward, right, up;
	UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, right, up );
	const Vector start = GetAbsOrigin() + up * 36.0f + right * side * 16.0f + forward * 32.0f;
	TraceResult closest;
	closest.flFraction = 1.0f;
	for( int i = 0; i < 3; i++ )
	{
		TraceResult tr;
		const Vector direction = right * side * RANDOM_FLOAT( 0.0f, 1.0f ) + up * RANDOM_FLOAT( -1.0f, 1.0f );
		UTIL_TraceLine( start, start + direction * 512.0f, dont_ignore_monsters, edict(), &tr );
		if( tr.flFraction < closest.flFraction )
			closest = tr;
	}
	if( closest.flFraction == 1.0f )
		return;

	CBaseEntity *hit = CBaseEntity::Instance( closest.pHit );
	const bool alive = hit && hit->pev->takedamage != DAMAGE_NO;
	CBeam *beam = CreateBeamFromVisual( GetVisual( alive ? VISUAL_HIT_BEAM : VISUAL_BEAM ));
	if( !beam )
		return;
	if( alive )
		beam->EntsInit( hit->entindex(), entindex( ));
	else
		beam->PointEntInit( closest.vecEndPos, entindex( ));
	beam->SetThink( &CBaseEntity::SUB_Remove );
	beam->SetNextThink( 1.0f );
	m_iBeams++;
}

void CGeneWormSpawn::DropTrooper( void )
{
	CBaseMonster *worm = m_hWorm != NULL ? m_hWorm->MyMonsterPointer() : NULL;
	if( !worm || worm->pev->deadflag != DEAD_NO )
		return;
	CBaseEntity *trooper = CreateEntityByName( "monster_shocktrooper" );
	if( !trooper )
		return;

	TraceResult tr;
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() - Vector( 0.0f, 0.0f, 2000.0f ), ignore_monsters, edict(), &tr );
	if( tr.fStartSolid )	// the portal went into a wall
		UTIL_TraceLine( GetAbsOrigin() + Vector( 0.0f, 0.0f, 1000.0f ), GetAbsOrigin() - Vector( 0.0f, 0.0f, 1000.0f ), ignore_monsters, edict(), &tr );
	trooper->SetAbsOrigin( ( tr.flFraction < 1.0f ? tr.vecEndPos : GetAbsOrigin( )) + Vector( 0.0f, 0.0f, 48.0f ));
	trooper->SetAbsAngles( GetAbsAngles( ));
	EntityTemplates_Inherit( trooper, worm );
	if( CBaseMonster *monster = trooper->MyMonsterPointer( ))
	{
		monster->m_iClass = worm->m_iClass;
		monster->m_fReverseRelationship = worm->m_fReverseRelationship;
	}
	if( DispatchSpawn( trooper->edict( )) < 0 )
		UTIL_Remove( trooper );
}

// Hurts like trigger_hurt, but once per blow. The gene worm switches it.
class CTriggerGeneWormHit : public CTriggerHurt
{
	DECLARE_CLASS( CTriggerGeneWormHit, CTriggerHurt );
public:
	void Precache( void ) override;
	void Spawn( void ) override;
	void BlowTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();

private:
	float	m_flLastBlowTime;
};

LINK_ENTITY_TO_CLASS( trigger_geneworm_hit, CTriggerGeneWormHit );

BEGIN_DATADESC( CTriggerGeneWormHit )
	DEFINE_FIELD( m_flLastBlowTime, FIELD_TIME ),
	DEFINE_FUNCTION( BlowTouch ),
END_DATADESC()

void CTriggerGeneWormHit::Precache( void )
{
	sound_script_default_t sound = SOUND_NPC_ATTACK_HIT;
	sound.name = SOUND_ATTACK_HIT;
	sound.attenuation = 0.1f;
	PrecacheSoundScript( sound );
}

void CTriggerGeneWormHit::Spawn( void )
{
	Precache();
	BaseClass::Spawn();
	if( !m_bitsDamageInflict )
		m_bitsDamageInflict = DMG_CRUSH;
	m_flLastBlowTime = -2.0f;
	SetTouch( &CTriggerGeneWormHit::BlowTouch );
}

void CTriggerGeneWormHit::BlowTouch( CBaseEntity *pOther )
{
	// everybody inside gets the same blow
	if( gpGlobals->time != m_flLastBlowTime && gpGlobals->time - m_flLastBlowTime < 2.0f )
		return;
	if( !pOther->pev->takedamage || FBitSet( pev->spawnflags, pOther->IsPlayer() ? SF_TRIGGER_HURT_NO_CLIENTS : SF_TRIGGER_HURT_CLIENTONLYTOUCH ))
		return;

	m_flLastBlowTime = gpGlobals->time;
	pOther->TakeDamage( pev, pev, pev->dmg ? pev->dmg : SkillValue( "geneworm_dmg_hit" ), m_bitsDamageInflict );
	EmitSoundScript( SOUND_ATTACK_HIT );

	if( !FStringNull( pev->target ) && ( pOther->IsPlayer() || !FBitSet( pev->spawnflags, SF_TRIGGER_HURT_CLIENTONLYFIRE )))
	{
		SUB_UseTargets( pOther, USE_TOGGLE, 0 );
		if( FBitSet( pev->spawnflags, SF_TRIGGER_HURT_TARGETONCE ))
			pev->target = NULL_STRING;
	}
}
