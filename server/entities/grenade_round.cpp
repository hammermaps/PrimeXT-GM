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
#include "grenade_round.h"
#include "skill.h"
#include "soundent.h"
#include "entity_sounds.h"

LINK_ENTITY_TO_CLASS( grenaderound, CGrenadeRound );

BEGIN_DATADESC( CGrenadeRound )
	DEFINE_FUNCTION( GrenadeTouch ),
	DEFINE_FUNCTION( GrenadeThink ),
END_DATADESC()

static const sound_script_default_t SOUND_BOUNCE = { "Grenade.Bounce", CHAN_VOICE,
	{ "weapons/grenade_hit1.wav", "weapons/grenade_hit2.wav", "weapons/grenade_hit3.wav" }, PITCH_NORM, 0.25f };

void CGrenadeRound::Precache( void )
{
	PRECACHE_MODEL( "models/pipebomb.mdl" );
	m_iTrail = PRECACHE_MODEL( "sprites/smoke.spr" );
	PrecacheSoundScript( SOUND_BOUNCE );
}

void CGrenadeRound::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "grenaderound" );
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;
	SET_MODEL( edict(), "models/pipebomb.mdl" );
	pev->skin = 1;
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	pev->dmg = gSkillData.plrDmgHandGrenade;
	m_fRegisteredSound = FALSE;
}

CGrenadeRound *CGrenadeRound::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &direction, float speed, float time )
{
	CGrenadeRound *round = GetClassPtr( (CGrenadeRound *)NULL );
	round->Spawn();
	UTIL_SetOrigin( round, origin );
	round->SetAbsAngles( angles );
	round->pev->owner = owner->edict();
	round->SetAbsVelocity( direction * speed + Vector( 0.0f, 0.0f, speed / 3.0f ));
	round->SetLocalAvelocity( Vector( 300.0f, 300.0f, 300.0f ));
	round->pev->friction = 0.5f;
	round->pev->dmgtime = gpGlobals->time + time;
	round->SetTouch( &CGrenadeRound::GrenadeTouch );
	round->SetThink( &CGrenadeRound::GrenadeThink );
	round->SetNextThink( 0.0f );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_LONG( round->entindex( ));
		WRITE_SHORT( round->m_iTrail );
		WRITE_BYTE( 20 );	// life
		WRITE_BYTE( 4 );	// width
		WRITE_BYTE( 224 );
		WRITE_BYTE( 224 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 200 );	// brightness
	MESSAGE_END();
	return round;
}

void CGrenadeRound::GrenadeTouch( CBaseEntity *pOther )
{
	if ( pOther->pev->takedamage == DAMAGE_AIM )
	{
		SetTouch( NULL );
		SetThink( NULL );
		Detonate();
		return;
	}

	if ( !m_fRegisteredSound )
	{
		// nearly at rest: everyone should leave the place
		Vector velocity = GetAbsVelocity();
		velocity.z *= 0.45f;
		if ( velocity.Length() <= 60.0f )
		{
			CSoundEnt::InsertSound( bits_SOUND_DANGER, GetAbsOrigin(), pev->dmg * 2.5f, 0.3f );
			m_fRegisteredSound = TRUE;
		}
	}

	if ( FBitSet( pev->flags, FL_ONGROUND ))
	{
		// a bit of static friction
		SetAbsVelocity( GetAbsVelocity() * 0.75f );
		if ( GetAbsVelocity().Length() <= 20.0f )
			SetLocalAvelocity( g_vecZero );
	}
	else
	{
		EmitSoundScript( "Grenade.Bounce" );
	}

	if ( GetAbsVelocity() == g_vecZero )
		SetLocalAvelocity( g_vecZero );
}

void CGrenadeRound::GrenadeThink( void )
{
	if ( !IsInWorld( ))
	{
		UTIL_Remove( this );
		return;
	}

	SetNextThink( 0.1f );
	const float left = pev->dmgtime - gpGlobals->time;
	if ( left < 1.0f )
		CSoundEnt::InsertSound( bits_SOUND_DANGER, GetAbsOrigin() + GetAbsVelocity() * Q_max( left, 0.0f ), 400, 0.1f );
	if ( left <= 0.0f )
		SetThink( &CGrenade::Detonate );
}
