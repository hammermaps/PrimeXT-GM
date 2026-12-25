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

// a nail, shot by env_blowercannon and tanks

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "entity_sounds.h"
#include "skill_values.h"

static const sound_script_default_t SOUND_NAIL_BODY = { "Nail.HitBody", CHAN_BODY, { "weapons/xbow_hitbod1.wav", "weapons/xbow_hitbod2.wav" }, { 105, 110 } };
static const sound_script_default_t SOUND_NAIL_WALL = { "Nail.HitWall", CHAN_BODY, { "weapons/ric1.wav", "weapons/ric2.wav", "weapons/ric3.wav", "weapons/ric4.wav", "weapons/ric5.wav" } };

class CNail : public CBaseEntity
{
	DECLARE_CLASS( CNail, CBaseEntity );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void EXPORT NailTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();
};

LINK_ENTITY_TO_CLASS( nail, CNail );

BEGIN_DATADESC( CNail )
	DEFINE_FUNCTION( NailTouch ),
END_DATADESC()

void CNail::Precache( void )
{
	PRECACHE_MODEL( "models/nail.mdl" );
	PrecacheSoundScript( "Nail.HitBody", SOUND_NAIL_BODY );
	PrecacheSoundScript( "Nail.HitWall", SOUND_NAIL_WALL );
}

void CNail::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_FLYMISSILE;
	pev->solid = SOLID_BBOX;
	SET_MODEL( edict(), "models/nail.mdl" );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	SetTouch( &CNail::NailTouch );
}

void CNail::NailTouch( CBaseEntity *pOther )
{
	SetTouch( NULL );

	TraceResult tr = UTIL_GetGlobalTrace();
	const Vector direction = GetAbsVelocity().Normalize();
	entvars_t *pevOwner = !FNullEnt( pev->owner ) ? VARS( pev->owner ) : pev;

	DecalGunshot( &tr, BULLET_PLAYER_9MM, tr.vecEndPos - direction, tr.vecEndPos + direction );

	if( pOther->pev->takedamage )
	{
		const bool player = FBitSet( pevOwner->flags, FL_CLIENT );
		ClearMultiDamage();
		pOther->TraceAttack( pevOwner, pev->dmg > 0.0f ? pev->dmg : SkillValue( player ? "plr_nail" : "nail" ), direction, &tr, DMG_BULLET | DMG_NEVERGIB );
		ApplyMultiDamage( pev, pevOwner );
		if( pOther->IsPlayer() || RANDOM_LONG( 0, 1 ))
			EmitSoundScript( "Nail.HitBody" );
	}
	else if( RANDOM_LONG( 0, 1 ))
	{
		EmitSoundScript( "Nail.HitWall" );
	}

	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time;
}
