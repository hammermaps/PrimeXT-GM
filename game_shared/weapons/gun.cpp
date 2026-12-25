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

#include "gun.h"
#include "minigun.h"
#include "weaponinfo.h"
#include "const.h"

#ifndef CLIENT_DLL
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "player.h"
#else
#define LOUD_GUN_VOLUME		0
#define NORMAL_GUN_VOLUME	0
#define BRIGHT_GUN_FLASH	0
#define NORMAL_GUN_FLASH	0
#endif

enum eagle_e
{
	EAGLE_IDLE1 = 0,
	EAGLE_IDLE2,
	EAGLE_IDLE3,
	EAGLE_IDLE4,
	EAGLE_IDLE5,
	EAGLE_SHOOT,
	EAGLE_SHOOT_EMPTY,
	EAGLE_RELOAD,
	EAGLE_RELOAD_NOT_EMPTY,
	EAGLE_DRAW,
	EAGLE_HOLSTER
};

enum m249_e
{
	M249_SLOWIDLE = 0,
	M249_IDLE2,
	M249_RELOAD,
	M249_RELOAD_END,
	M249_HOLSTER,
	M249_DEPLOY,
	M249_SHOOT1,
	M249_SHOOT2,
	M249_SHOOT3
};

enum sniper_e
{
	SNIPER_DRAW = 0,
	SNIPER_SLOWIDLE1,
	SNIPER_FIRE,
	SNIPER_FIRELASTROUND,
	SNIPER_RELOAD1,
	SNIPER_RELOAD2,
	SNIPER_RELOAD3,
	SNIPER_SLOWIDLE2,
	SNIPER_HOLSTER
};

static const int ZOOM_FOV = 18;
static const float LASER_SCALE = 0.5f;

static gun_params_t MakeEagle()
{
	gun_params_t p = {};
	p.name = "weapon_eagle";
	p.id = WEAPON_EAGLE;
	p.slot = 1;
	p.position = 2;
	p.weight = 15;
	p.ammo = "357";
	p.maxCarry = _357_MAX_CARRY;
	p.maxClip = 7;
	p.viewModel = "models/v_desert_eagle.mdl";
	p.worldModel = "models/w_desert_eagle.mdl";
	p.playerModel = "models/p_desert_eagle.mdl";
	p.animExt = "onehanded";
	p.drawAnim = EAGLE_DRAW;
	p.holsterAnim = EAGLE_HOLSTER;
	p.idle[0] = { EAGLE_IDLE1, 0.3f, 2.5f };
	p.idle[1] = { EAGLE_IDLE2, 0.3f, 2.5f };
	p.idle[2] = { EAGLE_IDLE3, 0.4f, 1.63f };
	p.idleAlt[0] = { EAGLE_IDLE5, 0.5f, 2.0f };
	p.idleAlt[1] = { EAGLE_IDLE4, 0.5f, 2.5f };
	p.fireAnims[0] = EAGLE_SHOOT;
	p.numFireAnims = 1;
	p.fireLastAnim = EAGLE_SHOOT_EMPTY;
	p.fireSound = "weapons/desert_eagle_fire.wav";
	p.minVolume = 0.92f;
	p.minPitch = 98;
	p.maxPitch = 101;
	p.damage = "plr_eagle";
	p.bulletType = BULLET_PLAYER_EAGLE;
	p.normal = { 0.1f, 0.22f };
	p.alt = { 0.001f, 0.5f };
	p.multiplayerSpread = 1.0f;
	p.autoaim = AUTOAIM_10DEGREES;
	p.volume = NORMAL_GUN_VOLUME;
	p.flash = NORMAL_GUN_FLASH;
	p.punchPitch[0] = p.punchPitch[1] = -4.0f;
	p.shells[0] = "models/shell.mdl";
	p.shellOffset = Vector( 18, 9, -9 );
	p.reloadAnim = EAGLE_RELOAD_NOT_EMPTY;
	p.reloadEmptyAnim = EAGLE_RELOAD;
	p.reloadTime = 1.5f;
	p.endReloadAnim = -1;
	p.altMode = gun_params_t::ALT_LASER;
	return p;
}

static gun_params_t MakeM249()
{
	gun_params_t p = {};
	p.name = "weapon_m249";
	p.id = WEAPON_M249;
	p.slot = 2;
	p.position = 3;
	p.weight = 15;
	p.ammo = "556";
	p.maxCarry = _556_MAX_CARRY;
	p.maxClip = 50;
	p.viewModel = "models/v_saw.mdl";
	p.worldModel = "models/w_saw.mdl";
	p.playerModel = "models/p_saw.mdl";
	p.animExt = "mp5";
	p.drawAnim = M249_DEPLOY;
	p.holsterAnim = M249_HOLSTER;
	p.idle[0] = { M249_SLOWIDLE, 0.8f, 5.0f };
	p.idle[1] = { M249_IDLE2, 0.2f, 155.0f / 25.0f };
	p.fireAnims[0] = M249_SHOOT1;
	p.fireAnims[1] = M249_SHOOT2;
	p.fireAnims[2] = M249_SHOOT3;
	p.numFireAnims = 3;
	p.fireLastAnim = -1;
	p.fireSound = "weapons/saw_fire1.wav";
	p.minVolume = 1.0f;
	p.minPitch = 94;
	p.maxPitch = 109;
	p.damage = "plr_556_bullet";
	p.bulletType = BULLET_PLAYER_556;
	p.normal = { 0.03490f, 0.067f };	// 4 degrees
	p.spreadDucking = 0.01745f;
	p.spreadMoving = 0.08716f;
	p.multiplayerSpread = 1.5f;
	p.autoaim = AUTOAIM_5DEGREES;
	p.volume = NORMAL_GUN_VOLUME;
	p.flash = NORMAL_GUN_FLASH;
	p.punchPitch[0] = -2.0f;
	p.punchPitch[1] = 2.0f;
	p.punchYaw[0] = -1.0f;
	p.punchYaw[1] = 1.0f;
	p.push = 35.0f;
	p.fireIdle = 0.2f;
	p.shells[0] = "models/saw_shell.mdl";
	p.shells[1] = "models/saw_link.mdl";
	p.shellOffset = Vector( 28, 4, -24 );
	p.reloadAnim = p.reloadEmptyAnim = M249_RELOAD;
	p.reloadTime = 1.33f;
	p.endReloadAnim = M249_RELOAD_END;
	p.endReloadAlways = true;
	p.endReloadTime = 2.4f;
	p.body = []( int clip ) { return clip <= 0 ? 8 : clip >= 8 ? 0 : 9 - clip; };	// the last rounds on the belt
	return p;
}

static gun_params_t MakeSniper()
{
	gun_params_t p = {};
	p.name = "weapon_sniperrifle";
	p.id = WEAPON_SNIPERRIFLE;
	p.slot = 2;
	p.position = 4;
	p.weight = 10;
	p.ammo = "762";
	p.maxCarry = _762_MAX_CARRY;
	p.maxClip = 5;
	p.viewModel = "models/v_m40a1.mdl";
	p.worldModel = "models/w_m40a1.mdl";
	p.playerModel = "models/p_m40a1.mdl";
	p.animExt = "bow";
	p.drawAnim = SNIPER_DRAW;
	p.holsterAnim = SNIPER_HOLSTER;
	p.idle[0] = { SNIPER_SLOWIDLE1, 1.0f, 67.5f / 16.0f };
	p.idleAlt[0] = { SNIPER_SLOWIDLE2, 1.0f, 80.0f / 16.0f };
	p.fireAnims[0] = SNIPER_FIRE;
	p.numFireAnims = 1;
	p.fireLastAnim = SNIPER_FIRELASTROUND;
	p.fireSound = "weapons/sniper_fire.wav";
	p.minVolume = 0.9f;
	p.minPitch = 98;
	p.maxPitch = 101;
	p.damage = "plr_762_bullet";
	p.bulletType = BULLET_PLAYER_762;
	p.normal = { 0.001f, 1.75f };
	p.multiplayerSpread = 1.0f;
	p.autoaim = AUTOAIM_2DEGREES;
	p.volume = LOUD_GUN_VOLUME;
	p.flash = BRIGHT_GUN_FLASH;
	p.punchPitch[0] = p.punchPitch[1] = -5.0f;
	p.fireIdle = 68.0f / 38.0f;
	p.reloadAnim = SNIPER_RELOAD3;
	p.reloadEmptyAnim = SNIPER_RELOAD1;
	p.reloadTime = 80.0f / 34.0f;
	p.endReloadAnim = SNIPER_RELOAD2;
	p.endReloadTime = 49.0f / 27.0f;
	p.altMode = gun_params_t::ALT_ZOOM;
	return p;
}

const gun_params_t g_eagleParams = MakeEagle();
const gun_params_t g_m249Params = MakeM249();
const gun_params_t g_sniperParams = MakeSniper();

const gun_params_t *GunParams( int weaponId )
{
	for( const gun_params_t *params : { &g_eagleParams, &g_m249Params, &g_sniperParams, &g_minigunParams } )
	{
		if( params->id == weaponId )
			return params;
	}
	return nullptr;
}

CGunWeaponContext::CGunWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, const gun_params_t &params ) :
	CBaseWeaponContext( std::move( layer )),
	m_params( params ),
	m_iLaserActive( 0 )
{
	m_iId = params.id;
	m_iDefaultAmmo = params.maxClip;
	m_usFire = m_pLayer->PrecacheEvent( "events/gun.sc" );
#ifndef CLIENT_DLL
	m_pSpot = nullptr;
#endif
}

int CGunWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	p->pszName = m_params.name;
	p->pszAmmo1 = m_params.ammo;
	p->iMaxAmmo1 = m_params.maxCarry;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = m_params.maxClip;
	p->iFlags = 0;
	p->iSlot = m_params.slot;
	p->iPosition = m_params.position;
	p->iId = m_iId;
	p->iWeight = m_params.weight;
	return 1;
}

void CGunWeaponContext::Animate( int anim )
{
	m_pLayer->SetWeaponBodygroup( ViewModelBody( ));
	SendWeaponAnim( anim, ViewModelBody( ));
}

bool CGunWeaponContext::Deploy()
{
	m_fInSpecialReload = 0;
	m_pLayer->SetWeaponBodygroup( ViewModelBody( ));
	return DefaultDeploy( const_cast<char *>( m_params.viewModel ), const_cast<char *>( m_params.playerModel ),
		m_params.drawAnim, const_cast<char *>( m_params.animExt ), ViewModelBody( ));
}

void CGunWeaponContext::Holster()
{
	m_fInReload = FALSE;
	m_fInSpecialReload = 0;
	Zoom( false );
	RemoveSpot();
	m_pLayer->SetPlayerNextAttackTime( m_pLayer->GetWeaponTimeBase( UsePredicting( )) + 0.5f );
	m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + 10.0f;
	Animate( m_params.holsterAnim );
}

float CGunWeaponContext::Spread() const
{
	float spread = m_iLaserActive ? m_params.alt.spread : m_params.normal.spread;
	if( m_params.spreadDucking && m_pLayer->IsPlayerDucking( ))
		spread = m_params.spreadDucking;
	else if( m_params.spreadMoving && m_pLayer->CheckPlayerButtonFlag( IN_FORWARD|IN_BACK|IN_MOVELEFT|IN_MOVERIGHT ))
		spread = m_params.spreadMoving;
	return m_pLayer->IsMultiplayer() ? spread * m_params.multiplayerSpread : spread;
}

void CGunWeaponContext::PrimaryAttack()
{
	if( m_fInSpecialReload )
		return;		// the weapon is still open

	if( m_pLayer->GetPlayerWaterlevel() == 3 || !HasRound( ))
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( 0.2f );
		return;
	}

	SpendRound();

	const uint32_t seed = m_pLayer->GetRandomSeed();
	const Vector origin = m_pLayer->GetGunPosition();
	matrix3x3 camera = m_pLayer->GetCameraOrientation();
	camera.SetForward( m_pLayer->GetAutoaimVector( m_params.autoaim ));
	const Vector forward = camera.GetForward();
	const Vector spread = m_pLayer->FireBullets( 1, origin, camera, 8192, Spread(), m_params.bulletType, seed );

	WeaponEventParams params = {};
	params.flags = WeaponEventFlags::NotHost;
	params.eventindex = m_usFire;
	params.origin = origin;
	params.angles = camera.GetAngles();
	params.fparam1 = spread.x;
	params.fparam2 = spread.y;
	params.iparam1 = m_iId;
	params.iparam2 = ViewModelBody();
	params.bparam1 = m_iClip == 0;
	if( m_pLayer->ShouldRunFuncs( ))
		m_pLayer->PlaybackWeaponEvent( params );

	m_pLayer->AddPlayerPunchangle( m_pLayer->GetRandomFloat( seed, m_params.punchPitch[0], m_params.punchPitch[1] ),
		m_pLayer->GetRandomFloat( seed + 1, m_params.punchYaw[0], m_params.punchYaw[1] ), 0.0f );

	if( m_params.push )
	{
		const Vector old = m_pLayer->GetPlayerVelocity();
		Vector velocity = old - forward * m_params.push;
		if( !m_pLayer->IsMultiplayer( ))
			velocity.z = old.z;
		m_pLayer->SetPlayerVelocity( velocity );
	}

#ifndef CLIENT_DLL
	CBasePlayer *player = m_pLayer->GetWeaponEntity()->m_pPlayer;
	player->m_iWeaponVolume = m_params.volume;
	player->m_iWeaponFlash = m_params.flash;
	player->pev->effects = (int)player->pev->effects | EF_MUZZLEFLASH;
	player->SetAnimation( PLAYER_ATTACK1 );

	if( !m_iClip && player->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		player->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	if( m_pSpot )
		m_pSpot->Suspend( 0.6f );	// the kick moves the spot
#endif

	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( m_iLaserActive ? m_params.alt.cycle : m_params.normal.cycle );
	m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) +
		( m_params.fireIdle ? m_params.fireIdle : m_pLayer->GetRandomFloat( seed, 10.0f, 15.0f ));
}

void CGunWeaponContext::SecondaryAttack()
{
	if( m_params.altMode == gun_params_t::ALT_NONE )
		return;

	if( m_params.altMode == gun_params_t::ALT_ZOOM )
	{
		if( m_fInSpecialReload )
			return;
		const bool on = m_pLayer->GetPlayerFOV() == 0.0f;
		Zoom( on );
#ifndef CLIENT_DLL
		if( on )
			m_pLayer->GetWeaponEntity()->m_pPlayer->EmitSoundScript( "SniperRifle.Zoom" );
#endif
	}
	else
	{
		m_iLaserActive = !m_iLaserActive;
		m_flTimeWeaponIdle = 0.0f;
#ifndef CLIENT_DLL
		m_pLayer->GetWeaponEntity()->m_pPlayer->EmitSoundScript( m_iLaserActive ? "Eagle.LaserOn" : "Eagle.LaserOff" );
#endif
		if( !m_iLaserActive )
			RemoveSpot();
	}
	m_flNextSecondaryAttack = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + 0.5f;
}

void CGunWeaponContext::Zoom( bool on )
{
	if( m_params.altMode == gun_params_t::ALT_ZOOM )
		m_pLayer->SetPlayerFOV( on ? ZOOM_FOV : 0.0f );	// 0 is the default field of view
}

void CGunWeaponContext::Reload()
{
	const bool empty = m_iClip <= 0;
	if( m_fInSpecialReload || m_flNextPrimaryAttack > m_pLayer->GetWeaponTimeBase( UsePredicting( )))
		return;

	m_pLayer->SetWeaponBodygroup( ViewModelBody( ));
	if( !DefaultReload( m_params.maxClip, empty ? m_params.reloadEmptyAnim : m_params.reloadAnim, m_params.reloadTime, ViewModelBody( )))
		return;

	Zoom( false );
	if( m_params.endReloadAnim >= 0 && ( empty || m_params.endReloadAlways ))
	{
		m_fInSpecialReload = 1;
		m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + m_params.reloadTime;
	}
#ifndef CLIENT_DLL
	if( m_pSpot )
		m_pSpot->Suspend( m_params.reloadTime + 0.1f );
#endif
}

void CGunWeaponContext::WeaponIdle()
{
	ResetEmptySound();
	m_pLayer->GetAutoaimVector( m_params.autoaim );

	if( m_flTimeWeaponIdle > m_pLayer->GetWeaponTimeBase( UsePredicting( )))
		return;

	if( m_fInSpecialReload )
	{
		m_fInSpecialReload = 0;
		Animate( m_params.endReloadAnim );
		m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( m_params.endReloadTime );
		m_flNextSecondaryAttack = m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + m_params.endReloadTime;
		return;
	}

	const bool empty = m_iClip <= 0;
	const bool alt = m_params.altMode == gun_params_t::ALT_ZOOM ? empty : m_iLaserActive != 0;
	if( empty && m_params.altMode == gun_params_t::ALT_LASER )
		return;		// all of these animations show a closed slide

	const gun_params_t::idle_t *idle = alt ? m_params.idleAlt : m_params.idle;
	const int count = alt ? 2 : 3;
	float random = m_pLayer->GetRandomFloat( m_pLayer->GetRandomSeed(), 0.0f, 1.0f );
	int index = 0;
	while( index < count - 1 && random > idle[index].chance && idle[index + 1].chance > 0.0f )
		random -= idle[index++].chance;

	Animate( idle[index].anim );
	m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + idle[index].time;
}

void CGunWeaponContext::ReadData( const weapon_data_s &data )
{
	m_iLaserActive = data.iuser1;
}

void CGunWeaponContext::WriteData( weapon_data_s &data ) const
{
	data.iuser1 = m_iLaserActive;
}

void CGunWeaponContext::RemoveSpot()
{
#ifndef CLIENT_DLL
	if( m_pSpot )
		UTIL_Remove( m_pSpot );
	m_pSpot = nullptr;
#endif
}

void CGunWeaponContext::UpdateSpot()
{
#ifndef CLIENT_DLL
	if( m_params.altMode != gun_params_t::ALT_LASER || !m_iLaserActive )
		return;

	if( !m_pSpot )
	{
		m_pSpot = CLaserSpot::CreateSpot();
		m_pSpot->pev->classname = MAKE_STRING( "eagle_laser" );	// rockets only follow a laser_spot
		m_pSpot->pev->scale = LASER_SCALE;
	}

	CBasePlayer *player = m_pLayer->GetWeaponEntity()->m_pPlayer;
	UTIL_MakeVectors( player->pev->v_angle );
	const Vector start = player->GetGunPosition();
	TraceResult tr;
	UTIL_TraceLine( start, start + gpGlobals->v_forward * 8192.0f, dont_ignore_monsters, player->edict(), &tr );
	UTIL_SetOrigin( m_pSpot, tr.vecEndPos );
#endif
}
