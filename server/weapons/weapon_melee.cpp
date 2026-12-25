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

#include "weapon_melee.h"
#include "player.h"
#include "server_weapon_layer_impl.h"

class CPipeWrench : public CMeleeWeapon
{
public:
	CPipeWrench() : CMeleeWeapon( g_pipeWrenchParams ) {}
};
LINK_ENTITY_TO_CLASS( weapon_pipewrench, CPipeWrench );

class CKnife : public CMeleeWeapon
{
public:
	CKnife() : CMeleeWeapon( g_knifeParams ) {}
};
LINK_ENTITY_TO_CLASS( weapon_knife, CKnife );

BEGIN_DATADESC( CMeleeWeapon )
	DEFINE_FUNCTION( SwingAgain ),
	DEFINE_FUNCTION( Smack ),
END_DATADESC()

static const sound_script_default_t SOUNDS_WRENCH[] =
{
	{ "PipeWrench.HitBody", CHAN_ITEM, { "weapons/pwrench_hitbod1.wav", "weapons/pwrench_hitbod2.wav", "weapons/pwrench_hitbod3.wav" } },
	{ "PipeWrench.HitWall", CHAN_ITEM, { "weapons/pwrench_hit1.wav", "weapons/pwrench_hit2.wav" }, { 98, 101 } },
	{ "PipeWrench.BigHitBody", CHAN_ITEM, { "weapons/pwrench_big_hitbod1.wav", "weapons/pwrench_big_hitbod2.wav" } },
};
static const sound_script_default_t SOUNDS_KNIFE[] =
{
	{ "Knife.HitBody", CHAN_ITEM, { "weapons/knife_hit_flesh1.wav", "weapons/knife_hit_flesh2.wav" } },
	{ "Knife.HitWall", CHAN_ITEM, { "weapons/knife_hit_wall1.wav", "weapons/knife_hit_wall2.wav" }, { 98, 101 } },
	{ "Knife.BigHitBody", CHAN_ITEM, { "weapons/knife_hit_flesh1.wav", "weapons/knife_hit_flesh2.wav" } },
};

CMeleeWeapon::CMeleeWeapon( const melee_params_t &params ) :
	m_params( params ),
	m_trHit{}
{
	m_pWeaponContext = std::make_unique<CMeleeWeaponContext>( std::make_unique<CServerWeaponLayerImpl>( this ), params );
}

void CMeleeWeapon::Spawn()
{
	Precache();
	SET_MODEL( edict(), m_params.worldModel );
	FallInit();
}

void CMeleeWeapon::Precache()
{
	PRECACHE_MODEL( m_params.viewModel );
	PRECACHE_MODEL( m_params.worldModel );
	PRECACHE_MODEL( m_params.playerModel );
	for( int i = 0; i < m_params.numMissSounds; i++ )
		PRECACHE_SOUND( m_params.missSounds[i] );
	if( m_params.bigMissSound )
		PRECACHE_SOUND( m_params.bigMissSound );
	for( const sound_script_default_t &sound : m_params.id == WEAPON_KNIFE ? SOUNDS_KNIFE : SOUNDS_WRENCH )
		PrecacheSoundScript( sound );
}

int CMeleeWeapon::AddToPlayer( CBasePlayer *pPlayer )
{
	if( !BaseClass::AddToPlayer( pPlayer ))
		return FALSE;
	pPlayer->NotifyWeaponPickup( m_pWeaponContext->m_iId );
	return TRUE;
}

void CMeleeWeapon::SwingAgain()
{
	static_cast<CMeleeWeaponContext *>( m_pWeaponContext.get( ))->Swing( false );
}

void CMeleeWeapon::DelayDecal( const TraceResult &tr )
{
	m_trHit = tr;
	SetThink( &CMeleeWeapon::Smack );
	pev->nextthink = gpGlobals->time + 0.2f;
}

void CMeleeWeapon::Smack()
{
	if( !m_pPlayer || !UTIL_IsValidEntity( m_trHit.pHit ))
		return;
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	const Vector start = m_pPlayer->GetGunPosition();
	DecalGunshot( &m_trHit, BULLET_PLAYER_CROWBAR, start, start + gpGlobals->v_forward * 32.0f );
}
