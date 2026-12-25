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

#include "melee.h"
#include "weaponinfo.h"

#ifndef CLIENT_DLL
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "skill_values.h"
#include "weapon_melee.h"
#endif

enum pwrench_e
{
	PIPEWRENCH_IDLE1 = 0,
	PIPEWRENCH_IDLE2,
	PIPEWRENCH_IDLE3,
	PIPEWRENCH_DRAW,
	PIPEWRENCH_HOLSTER,
	PIPEWRENCH_ATTACK1HIT,
	PIPEWRENCH_ATTACK1MISS,
	PIPEWRENCH_ATTACK2HIT,
	PIPEWRENCH_ATTACK2MISS,
	PIPEWRENCH_ATTACK3HIT,
	PIPEWRENCH_ATTACK3MISS,
	PIPEWRENCH_ATTACKBIGWIND,
	PIPEWRENCH_ATTACKBIGHIT,
	PIPEWRENCH_ATTACKBIGMISS,
	PIPEWRENCH_ATTACKBIGLOOP
};

enum knife_e
{
	KNIFE_IDLE1 = 0,
	KNIFE_DRAW,
	KNIFE_HOLSTER,
	KNIFE_ATTACK1,
	KNIFE_ATTACK1MISS,
	KNIFE_ATTACK2,
	KNIFE_ATTACK2HIT,
	KNIFE_ATTACK3,
	KNIFE_ATTACK3HIT,
	KNIFE_IDLE2,
	KNIFE_IDLE3,
	KNIFE_CHARGE,
	KNIFE_STAB
};

static const float MELEE_RANGE = 32.0f;
static const int BODY_HIT_VOLUME = 128;
static const int WALL_HIT_VOLUME = 512;
static const float MAX_WIND_TIME = 60.0f;

static melee_params_t MakePipeWrench()
{
	melee_params_t p = {};
	p.name = "weapon_pipewrench";
	p.id = WEAPON_PIPEWRENCH;
	p.position = 1;
	p.viewModel = "models/v_pipe_wrench.mdl";
	p.worldModel = "models/w_pipe_wrench.mdl";
	p.playerModel = "models/p_pipe_wrench.mdl";
	p.drawAnim = PIPEWRENCH_DRAW;
	p.holsterAnim = PIPEWRENCH_HOLSTER;
	p.idle[0] = { PIPEWRENCH_IDLE1, 0.3f, 2.0f };
	p.idle[1] = { PIPEWRENCH_IDLE2, 0.6f, 3.0f };
	p.idle[2] = { PIPEWRENCH_IDLE3, 0.1f, 3.0f };
	p.missAnims[0] = PIPEWRENCH_ATTACK1MISS;
	p.missAnims[1] = PIPEWRENCH_ATTACK2MISS;
	p.missAnims[2] = PIPEWRENCH_ATTACK3MISS;
	p.hitAnims[0] = PIPEWRENCH_ATTACK1HIT;
	p.hitAnims[1] = PIPEWRENCH_ATTACK2HIT;
	p.hitAnims[2] = PIPEWRENCH_ATTACK3HIT;
	p.numHitAnims = 3;
	p.cycle = 0.75f;
	p.hitCycle = 0.5f;
	p.damage = "plr_pipewrench";
	p.nextDamage = 0.5f;
	p.windAnim = PIPEWRENCH_ATTACKBIGWIND;
	p.bigMissAnim = PIPEWRENCH_ATTACKBIGMISS;
	p.bigHitAnim = PIPEWRENCH_ATTACKBIGHIT;
	p.windTime = 1.0f;
	p.bigCycle = 1.1f;
	p.bigDamage = "plr_pipewrench_wind_base";
	p.bigDamagePerSecond = "plr_pipewrench_wind_factor";
	p.bigDamageMax = "plr_pipewrench_wind_max";
	p.bigPunch = -2.0f;
	p.bigDecal = true;
	p.missSounds[0] = "weapons/pwrench_miss1.wav";
	p.missSounds[1] = "weapons/pwrench_miss2.wav";
	p.numMissSounds = 2;
	p.bigMissSound = "weapons/pwrench_big_miss.wav";
	p.sounds = "PipeWrench";
	return p;
}

static melee_params_t MakeKnife()
{
	melee_params_t p = {};
	p.name = "weapon_knife";
	p.id = WEAPON_KNIFE;
	p.position = 2;
	p.viewModel = "models/v_knife.mdl";
	p.worldModel = "models/w_knife.mdl";
	p.playerModel = "models/p_knife.mdl";
	p.drawAnim = KNIFE_DRAW;
	p.holsterAnim = KNIFE_HOLSTER;
	p.idle[0] = { KNIFE_IDLE1, 0.1f, 70.0f / 25.0f };
	p.idle[1] = { KNIFE_IDLE2, 0.4f, 160.0f / 30.0f };
	p.idle[2] = { KNIFE_IDLE3, 0.5f, 160.0f / 30.0f };
	p.missAnims[0] = KNIFE_ATTACK1MISS;
	p.missAnims[1] = KNIFE_ATTACK2;
	p.missAnims[2] = KNIFE_ATTACK3;
	p.hitAnims[0] = KNIFE_ATTACK2HIT;
	p.hitAnims[1] = KNIFE_ATTACK3HIT;
	p.numHitAnims = 2;
	p.cycle = 0.5f;
	p.hitCycle = 0.25f;
	p.damage = "plr_knife";
	p.nextDamage = 1.0f;
	p.windAnim = KNIFE_CHARGE;
	p.bigMissAnim = KNIFE_STAB;
	p.bigHitAnim = -1;
	p.windTime = 0.8f;
	p.bigCycle = 0.9f;
	p.bigDamage = "plr_knife_stab_base";
	p.bigDamagePerSecond = "plr_knife_stab_factor";
	p.bigDamageMax = "plr_knife_stab_max";
	p.missSounds[0] = "weapons/knife1.wav";
	p.missSounds[1] = "weapons/knife2.wav";
	p.missSounds[2] = "weapons/knife3.wav";
	p.numMissSounds = 3;
	p.sounds = "Knife";
	return p;
}

const melee_params_t g_pipeWrenchParams = MakePipeWrench();
const melee_params_t g_knifeParams = MakeKnife();

const melee_params_t *MeleeParams( int weaponId )
{
	for( const melee_params_t *params : { &g_pipeWrenchParams, &g_knifeParams } )
	{
		if( params->id == weaponId )
			return params;
	}
	return nullptr;
}

CMeleeWeaponContext::CMeleeWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, const melee_params_t &params ) :
	CBaseWeaponContext( std::move( layer )),
	m_params( params ),
	m_iWinding( 0 ),
	m_flWindTime( 0.0f ),
	m_iSwing( 0 )
{
	m_iId = params.id;
	m_iClip = -1;
	m_usSwing = m_pLayer->PrecacheEvent( "events/melee.sc" );
}

int CMeleeWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	p->pszName = m_params.name;
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iFlags = 0;
	p->iSlot = 0;
	p->iPosition = m_params.position;
	p->iId = m_iId;
	p->iWeight = 0;
	return 1;
}

bool CMeleeWeaponContext::Deploy()
{
	m_iWinding = 0;
	return DefaultDeploy( const_cast<char *>( m_params.viewModel ), const_cast<char *>( m_params.playerModel ),
		m_params.drawAnim, const_cast<char *>( "crowbar" ));
}

void CMeleeWeaponContext::Holster()
{
	m_iWinding = 0;
#ifndef CLIENT_DLL
	m_pLayer->GetWeaponEntity()->SetThink( nullptr );	// a second try of the last attack
#endif
	m_pLayer->SetPlayerNextAttackTime( m_pLayer->GetWeaponTimeBase( UsePredicting( )) + 0.5f );
	SendWeaponAnim( m_params.holsterAnim );
}

void CMeleeWeaponContext::PlaybackEvent( bool big )
{
	WeaponEventParams params = {};
	params.flags = WeaponEventFlags::NotHost;
	params.eventindex = m_usSwing;
	params.origin = m_pLayer->GetGunPosition();
	params.angles = m_pLayer->GetViewAngles();
	params.iparam1 = m_iId;
	params.bparam1 = big;
	if( m_pLayer->ShouldRunFuncs( ))
		m_pLayer->PlaybackWeaponEvent( params );
}

void CMeleeWeaponContext::PrimaryAttack()
{
	if( m_iWinding )
	{
		WeaponIdle();
		return;
	}

	if( !Swing( true ))
	{
#ifndef CLIENT_DLL
		CMeleeWeapon *weapon = static_cast<CMeleeWeapon *>( m_pLayer->GetWeaponEntity( ));
		weapon->SetThink( &CMeleeWeapon::SwingAgain );
		weapon->pev->nextthink = gpGlobals->time + 0.1f;
#endif
	}
}

void CMeleeWeaponContext::SecondaryAttack()
{
	if( !m_iWinding )
	{
		m_iWinding = 1;
		m_flWindTime = 0.0f;
		SendWeaponAnim( m_params.windAnim );
	}
	m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + 0.2f;
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + 0.1f;
}

bool CMeleeWeaponContext::Swing( bool first )
{
	if( first )
		PlaybackEvent( false );

	m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + 5.0f;
#ifdef CLIENT_DLL
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( m_params.cycle );
	m_flNextSecondaryAttack = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + m_params.cycle;
	return true;
#else
	float damage = SkillValue( m_params.damage );
	if( m_flNextPrimaryAttack + 1.0f > m_pLayer->GetWeaponTimeBase( UsePredicting( )) && !m_pLayer->IsMultiplayer( ))
		damage *= m_params.nextDamage;

	const bool hit = Hit( false, damage );
	if( first && !hit )
		m_pLayer->GetWeaponEntity()->m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	if( first || hit )
	{
		const float cycle = hit ? m_params.hitCycle : m_params.cycle;
		m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( cycle );
		m_flNextSecondaryAttack = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + cycle;
	}
	return hit;
#endif
}

void CMeleeWeaponContext::WeaponIdle()
{
	if( m_iWinding )
	{
		if( -m_flWindTime < m_params.windTime )
			return;

		m_iWinding = 0;
		PlaybackEvent( true );
#ifndef CLIENT_DLL
		const float damage = SkillValue( m_params.bigDamage ) - m_flWindTime * SkillValue( m_params.bigDamagePerSecond );
		m_pLayer->GetWeaponEntity()->m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
		if( Hit( true, Q_min( damage, SkillValue( m_params.bigDamageMax ))))
			m_pLayer->AddPlayerPunchangle( m_params.bigPunch, 0.0f, 0.0f );
#endif
		m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( m_params.bigCycle );
		m_flNextSecondaryAttack = m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + m_params.bigCycle;
		return;
	}

	if( m_flTimeWeaponIdle > m_pLayer->GetWeaponTimeBase( UsePredicting( )))
		return;

	float random = m_pLayer->GetRandomFloat( m_pLayer->GetRandomSeed(), 0.0f, 1.0f );
	int index = 0;
	while( index < 2 && random > m_params.idle[index].chance )
		random -= m_params.idle[index++].chance;
	SendWeaponAnim( m_params.idle[index].anim );
	m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + m_params.idle[index].time;
}

void CMeleeWeaponContext::ReadData( const weapon_data_s &data )
{
	m_iWinding = data.iuser1;
	m_flWindTime = data.fuser1;
}

void CMeleeWeaponContext::WriteData( weapon_data_s &data ) const
{
	data.iuser1 = m_iWinding;
	data.fuser1 = m_flWindTime;
}

void CMeleeWeaponContext::UpdateTimers( float time )
{
	m_flWindTime = Q_max( m_flWindTime - time, -MAX_WIND_TIME );
}

#ifndef CLIENT_DLL
bool CMeleeWeaponContext::Hit( bool big, float damage )
{
	CMeleeWeapon *weapon = static_cast<CMeleeWeapon *>( m_pLayer->GetWeaponEntity( ));
	CBasePlayer *player = weapon->m_pPlayer;

	UTIL_MakeVectors( player->pev->v_angle );
	const Vector forward = gpGlobals->v_forward;
	const Vector start = player->GetGunPosition();
	Vector end = start + forward * MELEE_RANGE;

	TraceResult tr;
	UTIL_TraceLine( start, end, dont_ignore_monsters, player->edict(), &tr );
	if( tr.flFraction >= 1.0f )
	{
		UTIL_TraceHull( start, end, dont_ignore_monsters, head_hull, player->edict(), &tr );
		if( tr.flFraction >= 1.0f )
			return false;

		CBaseEntity *touched = CBaseEntity::Instance( tr.pHit );
		if( !touched || touched->IsBSPModel( ))
			FindHullIntersection( start, tr, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX, player->edict( ));
		end = tr.vecEndPos;	// the point on the surface, the hull may have ended in front of it
	}

	const int anim = !big ? m_params.hitAnims[m_iSwing++ % m_params.numHitAnims] : m_params.bigHitAnim;
	if( anim >= 0 )
		SendWeaponAnim( anim );
	player->SetAnimation( PLAYER_ATTACK1 );

	CBaseEntity *entity = CBaseEntity::Instance( tr.pHit );
	if( !entity )
		return true;

	ClearMultiDamage();
	entity->TraceAttack( player->pev, damage, forward, &tr, DMG_CLUB );
	ApplyMultiDamage( player->pev, player->pev );

	const std::string sounds = m_params.sounds;
	if( entity->Classify() != CLASS_NONE && entity->Classify() != CLASS_MACHINE )
	{
		player->EmitSoundScript(( sounds + ( big ? ".BigHitBody" : ".HitBody" )).c_str( ));
		player->m_iWeaponVolume = BODY_HIT_VOLUME;
		return true;
	}

	const float volume = TEXTURETYPE_PlaySound( &tr, start, start + ( end - start ) * 2.0f, BULLET_PLAYER_CROWBAR );
	sound_modifier_t modifier;
	modifier.volumeScale = m_pLayer->IsMultiplayer() ? 1.0f : volume;	// there are no sounds of materials in multiplayer
	player->EmitSoundScript(( sounds + ".HitWall" ).c_str(), modifier );
	player->m_iWeaponVolume = WALL_HIT_VOLUME;

	if( !big || m_params.bigDecal )
		weapon->DelayDecal( tr );
	return true;
}
#endif
