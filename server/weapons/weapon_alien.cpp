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

#include "weapon_alien.h"
#include "player.h"
#include "gamerules.h"
#include "projectiles.h"
#include "weapons/alien_weapons.h"
#include "entities/displacer_ball.h"
#include "server_weapon_layer_impl.h"

extern edict_t *EntSelectSpawnPoint( CBaseEntity *pPlayer );

static const sound_script_default_t SOUNDS_SHOCK[] =
{
	{ "ShockRifle.Fire", CHAN_WEAPON, { "weapons/shock_fire.wav" } },
	{ "ShockRifle.Recharge", CHAN_ITEM, { "weapons/shock_recharge.wav" } },
	{ "ShockRifle.Discharge", CHAN_WEAPON, { "weapons/shock_discharge.wav" } },
};
static const sound_script_default_t SOUNDS_SPORE[] =
{
	{ "SporeLauncher.Fire", CHAN_WEAPON, { "weapons/splauncher_fire.wav" }, PITCH_NORM, 0.9f },
	{ "SporeLauncher.AltFire", CHAN_WEAPON, { "weapons/splauncher_altfire.wav" }, PITCH_NORM, 0.9f },
	{ "SporeLauncher.Reload", CHAN_ITEM, { "weapons/splauncher_reload.wav" }, PITCH_NORM, 0.7f },
	{ "SporeLauncher.Pet", CHAN_ITEM, { "weapons/splauncher_pet.wav" }, PITCH_NORM, 0.7f },
};
static const sound_script_default_t SOUNDS_DISPLACER[] =
{
	{ "Displacer.Fire", CHAN_WEAPON, { "weapons/displacer_fire.wav" } },
	{ "Displacer.Spin", CHAN_WEAPON, { "weapons/displacer_spin.wav" } },
	{ "Displacer.SpinTeleport", CHAN_WEAPON, { "weapons/displacer_spin2.wav" } },
	{ "Displacer.Teleport", CHAN_WEAPON, { "weapons/displacer_self.wav" } },
	{ "Displacer.Empty", CHAN_WEAPON, { "buttons/button11.wav" }, PITCH_NORM, 0.9f },
};

struct alien_weapon_t
{
	const char	*model, *viewModel, *playerModel;
	const char	*drawSound;		// played by the view model
	const char	*sprite;		// effect of the client
	const char	*projectile;
};

static const alien_weapon_t SHOCKRIFLE = { "models/w_shock_rifle.mdl", "models/v_shock.mdl", "models/p_shock.mdl", "weapons/shock_draw.wav", "sprites/lgtning.spr", "shock_beam" };
static const alien_weapon_t SPORELAUNCHER = { "models/w_spore_launcher.mdl", "models/v_spore_launcher.mdl", "models/p_spore_launcher.mdl", nullptr, "sprites/tinyspit.spr", "spore" };
static const alien_weapon_t DISPLACER = { "models/w_displacer.mdl", "models/v_displacer.mdl", "models/p_displacer.mdl", nullptr, "sprites/lgtning.spr", "displacer_ball" };

template <class CONTEXT, const alien_weapon_t &DATA>
class CAlienWeapon : public CBasePlayerWeapon
{
	DECLARE_CLASS( CAlienWeapon, CBasePlayerWeapon );
public:
	CAlienWeapon()
	{
		m_pWeaponContext = std::make_unique<CONTEXT>( std::make_unique<CServerWeaponLayerImpl>( this ));
	}

	void Spawn() override
	{
		Precache();
		SET_MODEL( edict(), DATA.model );
		FallInit();
		pev->animtime = gpGlobals->time;	// the weapons are alive
		pev->framerate = 1.0f;
	}

	void Precache() override
	{
		PRECACHE_MODEL( DATA.model );
		PRECACHE_MODEL( DATA.viewModel );
		PRECACHE_MODEL( DATA.playerModel );
		PRECACHE_MODEL( DATA.sprite );
		if( DATA.drawSound )
			PRECACHE_SOUND( DATA.drawSound );
		UTIL_PrecacheOther( DATA.projectile );
		PrecacheSounds();
	}

	int AddToPlayer( CBasePlayer *pPlayer ) override
	{
		if( !BaseClass::AddToPlayer( pPlayer ))
			return FALSE;
		pPlayer->NotifyWeaponPickup( m_pWeaponContext->m_iId );
		return TRUE;
	}

	void ItemPostFrameAlways() override;

private:
	void PrecacheSounds();
};

typedef CAlienWeapon<CShockRifleWeaponContext, SHOCKRIFLE> CShockRifle;
typedef CAlienWeapon<CSporeLauncherWeaponContext, SPORELAUNCHER> CSporeLauncher;
typedef CAlienWeapon<CDisplacerWeaponContext, DISPLACER> CDisplacer;

template<> void CShockRifle::ItemPostFrameAlways()
{
	static_cast<CShockRifleWeaponContext *>( m_pWeaponContext.get( ))->Recharge();
}
template<> void CSporeLauncher::ItemPostFrameAlways() {}
template<> void CDisplacer::ItemPostFrameAlways() {}

template<> void CShockRifle::PrecacheSounds()
{
	for( const sound_script_default_t &sound : SOUNDS_SHOCK )
		PrecacheSoundScript( sound );
}
template<> void CSporeLauncher::PrecacheSounds()
{
	for( const sound_script_default_t &sound : SOUNDS_SPORE )
		PrecacheSoundScript( sound );
}
template<> void CDisplacer::PrecacheSounds()
{
	for( const sound_script_default_t &sound : SOUNDS_DISPLACER )
		PrecacheSoundScript( sound );
}

LINK_ENTITY_TO_CLASS( weapon_shockrifle, CShockRifle );
LINK_ENTITY_TO_CLASS( weapon_sporelauncher, CSporeLauncher );
LINK_ENTITY_TO_CLASS( weapon_displacer, CDisplacer );

//
// where the displacer takes the player
//
#define SF_DISPLACER_TARGET_DISABLED	BIT( 0 )

class CDisplacerTarget : public CPointEntity
{
	DECLARE_CLASS( CDisplacerTarget, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		if( ShouldToggle( useType, !FBitSet( pev->spawnflags, SF_DISPLACER_TARGET_DISABLED )))
			pev->spawnflags ^= SF_DISPLACER_TARGET_DISABLED;
	}
	STATE GetState() override { return FBitSet( pev->spawnflags, SF_DISPLACER_TARGET_DISABLED ) ? STATE_OFF : STATE_ON; }
};

LINK_ENTITY_TO_CLASS( info_displacer_xen_target, CDisplacerTarget );
LINK_ENTITY_TO_CLASS( info_displacer_earth_target, CDisplacerTarget );

static CBaseEntity *FindTarget( const char *classname, const Vector &nearest )
{
	CBaseEntity *best = NULL, *target = NULL;
	float bestDistance = FLT_MAX;
	while(( target = UTIL_FindEntityByClassname( target, classname )) != NULL )
	{
		const float distance = ( target->GetAbsOrigin() - nearest ).Length();
		if( target->GetState() == STATE_ON && distance < bestDistance )
		{
			best = target;
			bestDistance = distance;
		}
	}
	return best;
}

CBaseEntity *Displacer_EarthTarget( const Vector &nearest )
{
	return FindTarget( "info_displacer_earth_target", nearest );
}

bool Displacer_Teleport( CBasePlayer *player )
{
	const bool deathmatch = g_pGameRules->IsMultiplayer() && !g_pGameRules->IsCoOp();
	CBaseEntity *target;
	if( deathmatch )
		target = CBaseEntity::Instance( EntSelectSpawnPoint( player ));
	else if( player->m_fInXen )
		target = Displacer_EarthTarget( player->m_vecDisplacerReturn );
	else
		target = FindTarget( "info_displacer_xen_target", player->GetAbsOrigin( ));

	if( !target || target == g_pWorld )
		return false;

	player->LetGoRope();
	player->EmitSoundScript( "Displacer.Teleport" );
	CDisplacerBall::CreateAt( player, player->GetAbsOrigin( ));

	const Vector old = player->GetAbsOrigin();
	const Vector origin = target->GetAbsOrigin() + Vector( 0.0f, 0.0f, deathmatch ? 1.0f : 1.0f - VEC_HULL_MIN.z );
	const Vector angles = target->GetAbsAngles();
	ClearBits( player->pev->flags, FL_ONGROUND );
	player->Teleport( &origin, &angles, &g_vecZero );
	player->pev->basevelocity = g_vecZero;
	player->pev->v_angle = angles;
	player->pev->fixangle = TRUE;

	if( !deathmatch )
	{
		if( player->m_fInXen )
			player->LeaveXen();
		else
		{
			player->m_fInXen = TRUE;
			player->m_vecDisplacerReturn = old;
			player->m_iDisplacerRoomtype = player->m_iSndRoomtype;
			player->pev->gravity = 0.6f;
		}
	}
	return true;
}
