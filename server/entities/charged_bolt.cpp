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
#include "charged_bolt.h"
#include "monsters.h"
#include "beam.h"
#include "entity_templates.h"
#include "skill_values.h"
#include "visuals.h"
#include "weapons.h"

constexpr float AURA_RADIUS = 32.0f;
constexpr float BEAM_LENGTH = 512.0f;

static const visual_default_t VISUAL_SPRITE = visual_default_t( "ChargedBolt.Sprite" ).Model( "sprites/blueflare2.spr" )
	.RenderMode( kRenderTransAdd ).Alpha( 255 ).Scale( 0.75f );
static const visual_default_t VISUAL_BEAM = visual_default_t( "ChargedBolt.Beam" ).Model( "sprites/lgtning.spr" )
	.Color( 180, 16, 255 ).Alpha( 255 ).Beam( 30, 80, 0 );
static const visual_default_t VISUAL_HIT_BEAM = visual_default_t( "ChargedBolt.HitBeam" ).Model( "sprites/lgtning.spr" )
	.Color( 255, 16, 255 ).Alpha( 255 ).Beam( 30, 20, 0 );

LINK_ENTITY_TO_CLASS( charged_bolt, CChargedBolt );

BEGIN_DATADESC( CChargedBolt )
	DEFINE_FIELD( m_flNextHurtTime, FIELD_TIME ),
	DEFINE_FIELD( m_flEndTime, FIELD_TIME ),
	DEFINE_FUNCTION( AnimateThink ),
	DEFINE_FUNCTION( FlyThink ),
	DEFINE_FUNCTION( FadeThink ),
	DEFINE_FUNCTION( BoltTouch ),
END_DATADESC()

void CChargedBolt::Precache( void )
{
	PrecacheVisual( VISUAL_SPRITE );
	PrecacheVisual( VISUAL_BEAM );
	PrecacheVisual( VISUAL_HIT_BEAM );
}

void CChargedBolt::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "charged_bolt" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_NOT;
	ApplyVisual( this, GetVisual( VISUAL_SPRITE ));
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	SetThink( &CChargedBolt::AnimateThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

CChargedBolt *CChargedBolt::Hold( CBaseEntity *owner, const Vector &origin )
{
	CChargedBolt *bolt = GetClassPtr( (CChargedBolt *)NULL );
	EntityTemplates_Inherit( bolt, owner );
	bolt->pev->owner = owner->edict();
	bolt->Spawn();
	UTIL_SetOrigin( bolt, origin );
	return bolt;
}

void CChargedBolt::Throw( const Vector &velocity )
{
	pev->solid = SOLID_BBOX;
	RelinkEntity( TRUE );
	SetAbsVelocity( velocity );
	SetTouch( &CChargedBolt::BoltTouch );
	SetThink( &CChargedBolt::FlyThink );
	m_flNextHurtTime = pev->nextthink = gpGlobals->time + 0.15f;
}

CChargedBolt *CChargedBolt::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity )
{
	CChargedBolt *bolt = Hold( owner, origin );
	bolt->SetAbsAngles( angles );
	bolt->Throw( velocity );
	return bolt;
}

float CChargedBolt::Damage( void )
{
	return pev->dmg > 0.0f ? pev->dmg : SkillValue( "voltigore_dmg_beam" );
}

void CChargedBolt::Animate( float interval )
{
	const int frames = MODEL_FRAMES( pev->modelindex );
	if( frames > 1 )
		pev->frame = fmod( pev->frame + pev->framerate * interval, (float)frames );
	pev->nextthink = gpGlobals->time + interval;
}

void CChargedBolt::AnimateThink( void )
{
	Animate( 0.1f );
}

void CChargedBolt::FlyThink( void )
{
	Animate( 0.05f );
	ArmBeam( -1.0f );
	ArmBeam( 1.0f );
	if( m_flNextHurtTime <= gpGlobals->time )
	{
		HurtNearby();
		m_flNextHurtTime = gpGlobals->time + 0.1f;
	}
}

void CChargedBolt::FadeThink( void )
{
	Animate( 0.1f );
	HurtNearby();
	if( m_flEndTime <= gpGlobals->time )
	{
		SetThink( &CBaseEntity::SUB_Remove );
		pev->nextthink = gpGlobals->time + 0.05f;
	}
}

// Lightning to the closest of three random places on one side. The oldest beam is used again.
void CChargedBolt::ArmBeam( float side )
{
	Vector forward, right, up;
	UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, right, up );
	const Vector start = GetAbsOrigin() + up * 36.0f + right * ( side * 16.0f ) + forward * 32.0f;

	TraceResult tr;
	tr.flFraction = 1.0f;
	for( int i = 0; i < 3; i++ )
	{
		const Vector direction = right * ( side * RANDOM_FLOAT( 0.0f, 1.0f )) + up * RANDOM_FLOAT( -1.0f, 1.0f );
		TraceResult ray;
		UTIL_TraceLine( start, start + direction * BEAM_LENGTH, dont_ignore_monsters, edict(), &ray );
		if( ray.flFraction < tr.flFraction )
			tr = ray;
	}
	if( tr.flFraction == 1.0f )
		return;

	CBaseEntity *hit = CBaseEntity::Instance( tr.pHit );
	const bool hurts = hit && hit->pev->takedamage != DAMAGE_NO;
	const visual_t *visual = GetVisual( hurts ? VISUAL_HIT_BEAM : VISUAL_BEAM );

	EHANDLE &slot = m_hBeams[m_iNextBeam];
	UTIL_Remove( slot );
	CBeam *beam = CreateBeamFromVisual( visual );
	slot = beam;
	if( !beam )
		return;
	SetBits( beam->pev->spawnflags, SF_BEAM_TEMPORARY );
	if( hurts )
		beam->EntsInit( entindex(), hit->entindex( ));
	else
		beam->PointEntInit( tr.vecEndPos, entindex( ));
	m_iNextBeam = ( m_iNextBeam + 1 ) % BEAM_COUNT;
}

void CChargedBolt::ClearBeams( void )
{
	for( EHANDLE &beam : m_hBeams )
	{
		UTIL_Remove( beam );
		beam = NULL;
	}
}

// friends of the owner are safe
void CChargedBolt::HurtNearby( void )
{
	CBaseEntity *owner = FNullEnt( pev->owner ) ? NULL : CBaseEntity::Instance( pev->owner );
	CBaseMonster *monster = owner ? owner->MyMonsterPointer() : NULL;
	const Vector origin = GetAbsOrigin();

	CBaseEntity *next = UTIL_FindEntityInSphere( NULL, origin, AURA_RADIUS );
	while( CBaseEntity *entity = next )
	{
		next = UTIL_FindEntityInSphere( entity, origin, AURA_RADIUS );
		if( entity == this || entity == owner || entity->pev->takedamage == DAMAGE_NO )
			continue;
		if( monster && monster->IRelationship( entity ) == R_AL )
			continue;

		TraceResult tr;
		UTIL_TraceLine( origin, entity->BodyTarget( origin ), ignore_monsters, edict(), &tr );
		if( tr.flFraction != 1.0f && tr.pHit != entity->edict( ))
			continue;
		const float distance = Q_min(( tr.vecEndPos - origin ).Length(), AURA_RADIUS );
		const float damage = Damage() * ( 1.0f - distance / AURA_RADIUS );
		if( damage > 0.0f )
			entity->TakeDamage( pev, owner ? owner->pev : pev, damage, DMG_SHOCK );
	}
}

void CChargedBolt::BoltTouch( CBaseEntity *pOther )
{
	SetTouch( NULL );
	TraceResult tr = UTIL_GetGlobalTrace();
	const Vector direction = GetAbsVelocity().Normalize();

	if( pOther->pev->takedamage != DAMAGE_NO )
	{
		entvars_t *attacker = FNullEnt( pev->owner ) ? pev : VARS( pev->owner );
		ClearMultiDamage();
		pOther->TraceAttack( attacker, Damage(), direction, &tr, DMG_SHOCK | DMG_ALWAYSGIB );
		ApplyMultiDamage( pev, attacker );
	}
	else if( pOther->entindex() == 0 )
	{
		UTIL_DecalTrace( &tr, va( "{scorch%d", RANDOM_LONG( 1, 2 )));
	}

	SetAbsVelocity( g_vecZero );
	SetThink( &CChargedBolt::FadeThink );
	pev->nextthink = gpGlobals->time + 0.05f;
	m_flEndTime = gpGlobals->time + 0.3f;
}

void CChargedBolt::UpdateOnRemove( void )
{
	ClearBeams();
	BaseClass::UpdateOnRemove();
}
