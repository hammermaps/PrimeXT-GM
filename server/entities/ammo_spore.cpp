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
// Plant of Opposing Force that carries ammo for the spore launcher and throws a spore if it gets hurt

#include "spore.h"
#include "player.h"
#include "weapons.h"
#include "visuals.h"

static const sound_script_default_t SOUND_AMMO = { "Spore.Ammo", CHAN_ITEM, { "weapons/spore_ammo.wav" } };
static const sound_script_default_t SOUND_PUKE = { "Spore.AmmoPuke", CHAN_WEAPON, {} };
static const visual_default_t VISUAL_PUKE = visual_default_t( "Spore.AmmoSprite" ).Model( "sprites/spore_exp_c_01.spr" )
	.RenderMode( kRenderGlow ).Color( 255, 255, 255 ).RenderFx( kRenderFxNoDissipation ).Alpha( 255 ).Scale( 1.0f ).Framerate( 12.0f );

constexpr int AMMO_GIVE = 1, AMMO_MAX = 20;

class CSporeAmmo : public CBaseEntity
{
	DECLARE_CLASS( CSporeAmmo, CBaseEntity );
public:
	void Precache( void );
	void Spawn( void );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void IdleThink( void );
	void AmmoTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();

private:
	// sequences of the model
	enum { IDLE_EMPTY = 0, SPAWN_UP, SNATCH_UP, SPAWN_DOWN, SNATCH_DOWN, IDLE_FULL };

	void Play( int sequence, float nextThink );
	void Empty( void );
};

LINK_ENTITY_TO_CLASS( ammo_spore, CSporeAmmo );

BEGIN_DATADESC( CSporeAmmo )
	DEFINE_FUNCTION( IdleThink ),
	DEFINE_FUNCTION( AmmoTouch ),
END_DATADESC()

void CSporeAmmo::Precache( void )
{
	if( FStringNull( pev->model ))
		pev->model = MAKE_STRING( "models/spore_ammo.mdl" );
	PRECACHE_MODEL( GetModel( ));
	PrecacheSoundScript( SOUND_AMMO );
	PrecacheSoundScript( SOUND_PUKE );
	PrecacheVisual( VISUAL_PUKE );
	UTIL_PrecacheOther( "spore" );
}

void CSporeAmmo::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), GetModel( ));
	UTIL_SetSize( pev, Vector( -16.0f, -16.0f, -16.0f ), Vector( 16.0f, 16.0f, 16.0f ));

	pev->takedamage = DAMAGE_YES;
	pev->solid = SOLID_BBOX;
	pev->movetype = MOVETYPE_NONE;
	pev->framerate = 1.0f;
	pev->health = 1.0f;
	pev->body = 1;

	SetAbsOrigin( GetAbsOrigin() + Vector( 0.0f, 0.0f, 16.0f ));
	SetAbsAngles( GetAbsAngles() - Vector( 90.0f, 0.0f, 0.0f ));

	SetThink( &CSporeAmmo::IdleThink );
	SetTouch( &CSporeAmmo::AmmoTouch );
	Play( SPAWN_DOWN, 4.0f );
}

void CSporeAmmo::Play( int sequence, float nextThink )
{
	pev->sequence = sequence;
	pev->frame = 0.0f;
	pev->animtime = gpGlobals->time;
	pev->nextthink = nextThink > 0.0f ? gpGlobals->time + nextThink : 0.0f;
}

void CSporeAmmo::Empty( void )
{
	pev->body = 0;
	Play( SNATCH_DOWN, 0.66f );
}

void CSporeAmmo::IdleThink( void )
{
	switch( pev->sequence )
	{
	case SPAWN_DOWN:
		Play( IDLE_FULL, 0.0f );
		break;
	case SNATCH_DOWN:
		Play( IDLE_EMPTY, 10.0f );
		break;
	case IDLE_EMPTY:
		pev->body = 1;
		Play( SPAWN_DOWN, 4.0f );
		break;
	}
}

int CSporeAmmo::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( !pev->body )
		return 0;

	Vector angles = GetAbsAngles() + Vector( -90.0f, 180.0f, 0.0f );
	for( int i = 0; i < 3; i++ )
		angles[i] += RANDOM_FLOAT( -20.0f, 20.0f );
	UTIL_MakeVectors( angles );
	const Vector forward = gpGlobals->v_forward;

	CSpore::Shoot( this, GetAbsOrigin(), angles, forward * 800.0f, CSpore::PUKED );
	EmitSoundScript( SOUND_PUKE.name );
	SendVisualSprite( GetAbsOrigin() + forward * 16.0f, GetVisual( VISUAL_PUKE ));
	Empty();
	return 1;
}

void CSporeAmmo::AmmoTouch( CBaseEntity *pOther )
{
	if( !pOther->IsPlayer() || !pev->body )
		return;
	if( pOther->GiveAmmo( AMMO_GIVE, "spores", AMMO_MAX ) == -1 )
		return;

	EmitSoundScript( SOUND_AMMO.name );
	Empty();
}
