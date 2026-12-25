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

#include "alien_weapons.h"
#include "weaponinfo.h"
#include "const.h"
#include <cfloat>

#ifndef CLIENT_DLL
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "player.h"
#include "projectiles.h"
#include "skill_values.h"
#include "weapon_alien.h"
#endif

enum shockrifle_e
{
	SHOCK_IDLE1 = 0,
	SHOCK_FIRE,
	SHOCK_DRAW,
	SHOCK_HOLSTER,
	SHOCK_IDLE3
};

enum sporelauncher_e
{
	SPLAUNCHER_IDLE = 0,
	SPLAUNCHER_FIDGET,
	SPLAUNCHER_RELOAD_REACH,
	SPLAUNCHER_RELOAD_LOAD,
	SPLAUNCHER_RELOAD_AIM,
	SPLAUNCHER_FIRE,
	SPLAUNCHER_HOLSTER1,
	SPLAUNCHER_DRAW1,
	SPLAUNCHER_IDLE2
};

enum displacer_e
{
	DISPLACER_IDLE1 = 0,
	DISPLACER_IDLE2,
	DISPLACER_SPINUP,
	DISPLACER_SPIN,
	DISPLACER_FIRE,
	DISPLACER_DRAW,
	DISPLACER_HOLSTER
};

static const float SPIN_TIME = 0.9f;
static const int BALL_AMMO = 20, TELEPORT_AMMO = 60;

CAlienWeaponContext::CAlienWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, int id ) :
	CBaseWeaponContext( std::move( layer ))
{
	m_iId = id;
	m_usEffect = m_pLayer->PrecacheEvent( "events/alien_weapon.sc" );
}

void CAlienWeaponContext::FillItemInfo( ItemInfo *p, const char *name, int slot, int position, int weight, const char *ammo, int maxAmmo, int maxClip, int flags ) const
{
	p->pszName = name;
	p->pszAmmo1 = ammo;
	p->iMaxAmmo1 = maxAmmo;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = maxClip;
	p->iSlot = slot;
	p->iPosition = position;
	p->iId = m_iId;
	p->iFlags = flags;
	p->iWeight = weight;
}

bool CAlienWeaponContext::PlayIdle( const idle_t *idle, int count )
{
	float random = m_pLayer->GetRandomFloat( m_pLayer->GetRandomSeed(), 0.0f, 1.0f );
	int index = 0;
	while( index < count - 1 && random > idle[index].chance )
		random -= idle[index++].chance;
	SendWeaponAnim( idle[index].anim );
	m_flTimeWeaponIdle = Now( idle[index].time );
	return index == count - 1;
}

void CAlienWeaponContext::PlaybackEffect( int effect )
{
	WeaponEventParams params = {};
	params.flags = WeaponEventFlags::NotHost;
	params.eventindex = m_usEffect;
	params.origin = m_pLayer->GetGunPosition();
	params.angles = m_pLayer->GetViewAngles();
	params.iparam1 = m_iId;
	params.bparam1 = effect;
	if( m_pLayer->ShouldRunFuncs( ))
		m_pLayer->PlaybackWeaponEvent( params );
}

#ifndef CLIENT_DLL
CBasePlayer *CAlienWeaponContext::Player()
{
	return m_pLayer->GetWeaponEntity()->m_pPlayer;
}

void CAlienWeaponContext::Launch( const char *projectile, const Vector &offset )
{
	CBasePlayer *player = Player();
	const Vector aim = m_pLayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	UTIL_MakeVectors( player->pev->v_angle + player->pev->punchangle );
	const Vector eyes = player->GetGunPosition();

	projectile_launch_t launch;
	launch.name = projectile;
	launch.origin = eyes + gpGlobals->v_forward * offset.x + gpGlobals->v_right * offset.y + gpGlobals->v_up * offset.z;

	TraceResult tr;
	UTIL_TraceLine( eyes, eyes + aim * 8192.0f, dont_ignore_monsters, player->edict(), &tr );
	launch.direction = ( tr.vecEndPos - launch.origin ).Normalize();
	if( DotProduct( launch.direction, aim ) < 0.7f )
		launch.direction = aim;		// too close to the wall

	// not into the wall the player stands at
	UTIL_TraceLine( eyes, launch.origin, dont_ignore_monsters, player->edict(), &tr );
	if( tr.flFraction < 1.0f )
		launch.origin = eyes;

	launch.angles = UTIL_VecToAngles( launch.direction );
	launch.owner = player;
	LaunchProjectile( launch );
}
#endif

//
// shock rifle
//
CShockRifleWeaponContext::CShockRifleWeaponContext( std::unique_ptr<IWeaponLayer> &&layer ) :
	CAlienWeaponContext( std::move( layer ), WEAPON_SHOCKRIFLE ),
	m_flRechargeTime( 0.0f )
{
	m_iDefaultAmmo = SHOCK_MAX_CARRY;
}

int CShockRifleWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	FillItemInfo( p, "weapon_shockrifle", 3, 4, 15, "Shocks", SHOCK_MAX_CARRY, WEAPON_NOCLIP,
		ITEM_FLAG_NOAUTOSWITCHEMPTY | ITEM_FLAG_NOAUTORELOAD | ITEM_FLAG_SELECTONEMPTY );
	return 1;
}

bool CShockRifleWeaponContext::Deploy()
{
	return DefaultDeploy( "models/v_shock.mdl", "models/p_shock.mdl", SHOCK_DRAW, "bow" );
}

void CShockRifleWeaponContext::Holster()
{
	m_pLayer->SetPlayerNextAttackTime( Now( 0.5f ));
	SendWeaponAnim( SHOCK_HOLSTER );
}

void CShockRifleWeaponContext::PrimaryAttack()
{
	const int ammo = m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType );
	if( ammo <= 0 )
	{
		BlockAttacks( 0.2f );
		return;
	}

	if( m_pLayer->GetPlayerWaterlevel() == 3 )
	{
		// the whole charge at once
		m_pLayer->SetPlayerAmmo( m_iPrimaryAmmoType, 0 );
		BlockAttacks( 0.5f );
#ifndef CLIENT_DLL
		CBasePlayer *player = Player();
		const float damage = SkillValue( "plr_shockroach_discharge_factor" ) * ammo;
		player->EmitSoundScript( "ShockRifle.Discharge" );
		m_flRechargeTime = gpGlobals->time + 1.0f;
		::RadiusDamage( player->GetAbsOrigin(), player->pev, player->pev, damage, damage * 1.5f, CLASS_NONE, DMG_SHOCK | DMG_ALWAYSGIB );
#endif
		return;
	}

	m_pLayer->SetPlayerAmmo( m_iPrimaryAmmoType, ammo - 1 );
	SendWeaponAnim( SHOCK_FIRE );
	PlaybackEffect( ALIEN_EFFECT_FIRE );
#ifndef CLIENT_DLL
	CBasePlayer *player = Player();
	player->SetAnimation( PLAYER_ATTACK1 );
	player->EmitSoundScript( "ShockRifle.Fire" );
	player->m_iWeaponVolume = QUIET_GUN_VOLUME;
	player->m_iWeaponFlash = DIM_GUN_FLASH;
	Launch( "shock_beam", Vector( 8.0f, 9.0f, -7.0f ));
	m_flRechargeTime = gpGlobals->time + 1.0f;
#endif
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( m_pLayer->IsMultiplayer() ? 0.1f : 0.2f );
	m_flTimeWeaponIdle = Now( 0.33f );
}

void CShockRifleWeaponContext::Recharge()
{
#ifndef CLIENT_DLL
	CBasePlayer *player = Player();
	if( m_flRechargeTime > gpGlobals->time || player->m_rgAmmo[m_iPrimaryAmmoType] >= player->GetMaxAmmo( m_iPrimaryAmmoType ))
		return;
	player->m_rgAmmo[m_iPrimaryAmmoType]++;
	player->EmitSoundScript( "ShockRifle.Recharge" );
	m_flRechargeTime = gpGlobals->time + ( m_pLayer->IsMultiplayer() ? 0.25f : 0.5f );
#endif
}

void CShockRifleWeaponContext::WeaponIdle()
{
	static const idle_t IDLE[] = { { SHOCK_IDLE3, 0.8f, 3.3f }, { SHOCK_IDLE1, 0.2f, 3.3f } };
	m_pLayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	if( m_flTimeWeaponIdle <= Now( ))
		PlayIdle( IDLE, 2 );
}

//
// spore launcher
//
CSporeLauncherWeaponContext::CSporeLauncherWeaponContext( std::unique_ptr<IWeaponLayer> &&layer ) :
	CAlienWeaponContext( std::move( layer ), WEAPON_SPORELAUNCHER )
{
	m_iDefaultAmmo = 5;
}

int CSporeLauncherWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	FillItemInfo( p, "weapon_sporelauncher", 3, 5, 20, "spores", SPORE_MAX_CARRY, 5, 0 );
	return 1;
}

bool CSporeLauncherWeaponContext::Deploy()
{
	m_fInSpecialReload = 0;
	return DefaultDeploy( "models/v_spore_launcher.mdl", "models/p_spore_launcher.mdl", SPLAUNCHER_DRAW1, "rpg" );
}

void CSporeLauncherWeaponContext::Holster()
{
	m_fInSpecialReload = 0;
	m_pLayer->SetPlayerNextAttackTime( Now( 0.5f ));
	SendWeaponAnim( SPLAUNCHER_HOLSTER1 );
}

void CSporeLauncherWeaponContext::Fire( bool bouncy )
{
	if( m_iClip <= 0 )
	{
		Reload();
		return;
	}

	m_iClip--;
	m_fInSpecialReload = 0;
	SendWeaponAnim( SPLAUNCHER_FIRE );
	PlaybackEffect( ALIEN_EFFECT_FIRE );
#ifndef CLIENT_DLL
	CBasePlayer *player = Player();
	player->SetAnimation( PLAYER_ATTACK1 );
	player->EmitSoundScript( bouncy ? "SporeLauncher.AltFire" : "SporeLauncher.Fire" );
	player->m_iWeaponVolume = LOUD_GUN_VOLUME;
	player->m_iWeaponFlash = BRIGHT_GUN_FLASH;
	Launch( bouncy ? "spore bouncy" : "spore rocket", Vector( 16.0f, 8.0f, -8.0f ));
#endif
	m_pLayer->AddPlayerPunchangle( -3.0f, 0.0f, 0.0f );
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( 0.5f );
	m_flNextSecondaryAttack = m_flTimeWeaponIdle = Now( 0.5f );
}

// one spore after the other, an attack ends it
void CSporeLauncherWeaponContext::Reload()
{
	if( m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType ) <= 0 || m_iClip >= ClipSize() || m_flNextPrimaryAttack > Now( ))
		return;

	if( m_fInSpecialReload == 0 )
	{
		m_fInSpecialReload = 1;
		SendWeaponAnim( SPLAUNCHER_RELOAD_REACH );
		m_pLayer->SetPlayerNextAttackTime( Now( 0.7f ));
		m_flTimeWeaponIdle = Now( 0.7f );
		return;
	}

	if( m_flTimeWeaponIdle > Now( ))
		return;

	if( m_fInSpecialReload == 1 )
	{
		m_fInSpecialReload = 2;
		SendWeaponAnim( SPLAUNCHER_RELOAD_LOAD );
		m_flTimeWeaponIdle = Now( 1.0f );
#ifndef CLIENT_DLL
		Player()->EmitSoundScript( "SporeLauncher.Reload" );
#endif
	}
	else
	{
		m_iClip++;
		m_pLayer->SetPlayerAmmo( m_iPrimaryAmmoType, m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType ) - 1 );
		m_fInSpecialReload = 1;
	}
}

void CSporeLauncherWeaponContext::WeaponIdle()
{
	static const idle_t IDLE[] = { { SPLAUNCHER_IDLE, 0.75f, 2.0f }, { SPLAUNCHER_IDLE2, 0.2f, 4.0f }, { SPLAUNCHER_FIDGET, 0.05f, 4.0f } };
	m_pLayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	if( m_flTimeWeaponIdle > Now( ))
		return;

	if( m_fInSpecialReload )
	{
		if( m_iClip < ClipSize() && m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType ) > 0 )
		{
			Reload();
			return;
		}
		m_fInSpecialReload = 0;
		SendWeaponAnim( SPLAUNCHER_RELOAD_AIM );
		m_flTimeWeaponIdle = Now( 0.8f );
		return;
	}

	if( PlayIdle( IDLE, 3 ))
	{
#ifndef CLIENT_DLL
		Player()->EmitSoundScript( "SporeLauncher.Pet" );
#endif
	}
}

//
// displacer
//
CDisplacerWeaponContext::CDisplacerWeaponContext( std::unique_ptr<IWeaponLayer> &&layer ) :
	CAlienWeaponContext( std::move( layer ), WEAPON_DISPLACER ),
	m_iMode( MODE_NONE ),
	m_flSpinTime( 0.0f )
{
	m_iDefaultAmmo = 40;
}

int CDisplacerWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	FillItemInfo( p, "weapon_displacer", 3, 6, 20, "uranium", URANIUM_MAX_CARRY, WEAPON_NOCLIP, 0 );
	return 1;
}

bool CDisplacerWeaponContext::Deploy()
{
	m_iMode = MODE_NONE;
	return DefaultDeploy( "models/v_displacer.mdl", "models/p_displacer.mdl", DISPLACER_DRAW, "egon" );
}

void CDisplacerWeaponContext::StopSpin()
{
#ifndef CLIENT_DLL
	if( m_iMode != MODE_NONE )
		Player()->StopSoundScript( m_iMode == MODE_BALL ? "Displacer.Spin" : "Displacer.SpinTeleport" );
#endif
	m_iMode = MODE_NONE;
}

void CDisplacerWeaponContext::Holster()
{
	StopSpin();
	m_pLayer->SetPlayerNextAttackTime( Now( 1.0f ));
	m_flTimeWeaponIdle = Now( 1.0f );
	SendWeaponAnim( DISPLACER_HOLSTER );
}

void CDisplacerWeaponContext::SpinUp( mode_e mode )
{
	if( m_iMode != MODE_NONE )
		return;

	if( m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType ) < ( mode == MODE_BALL ? BALL_AMMO : TELEPORT_AMMO ))
	{
#ifndef CLIENT_DLL
		Player()->EmitSoundScript( "Displacer.Empty" );
#endif
		BlockAttacks( 0.5f );
		return;
	}

	m_iMode = mode;
	m_flSpinTime = SPIN_TIME;
	SendWeaponAnim( DISPLACER_SPINUP );
	PlaybackEffect( ALIEN_EFFECT_SPIN );
#ifndef CLIENT_DLL
	Player()->EmitSoundScript( mode == MODE_BALL ? "Displacer.Spin" : "Displacer.SpinTeleport" );
#endif
	m_flTimeWeaponIdle = Now( 1.3f );
	BlockAttacks( mode == MODE_BALL ? 1.6f : 4.0f );
}

void CDisplacerWeaponContext::WeaponIdle()
{
	static const idle_t IDLE[] = { { DISPLACER_IDLE1, 0.5f, 3.0f }, { DISPLACER_IDLE2, 0.5f, 3.0f } };
	if( m_iMode == MODE_NONE )
	{
		if( m_flTimeWeaponIdle <= Now( ))
			PlayIdle( IDLE, 2 );
		return;
	}

	if( m_flSpinTime > 0.0f )
		return;

	const bool teleport = m_iMode == MODE_TELEPORT;
	StopSpin();
	if( !teleport )
	{
		m_pLayer->SetPlayerAmmo( m_iPrimaryAmmoType, m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType ) - BALL_AMMO );
		SendWeaponAnim( DISPLACER_FIRE );
		m_pLayer->AddPlayerPunchangle( -2.0f, 0.0f, 0.0f );
	}
#ifndef CLIENT_DLL
	CBasePlayer *player = Player();
	player->SetAnimation( PLAYER_ATTACK1 );
	if( !teleport )
	{
		player->EmitSoundScript( "Displacer.Fire" );
		player->m_iWeaponVolume = LOUD_GUN_VOLUME;
		player->m_iWeaponFlash = BRIGHT_GUN_FLASH;
		Launch( "displacer_ball", Vector( 22.0f, 8.0f, -12.0f ));
	}
	else
	{
		if( Displacer_Teleport( player ))
			player->m_rgAmmo[m_iPrimaryAmmoType] -= TELEPORT_AMMO;
		else
			player->EmitSoundScript( "Displacer.Empty" );
		BlockAttacks( 2.0f );
	}
#endif
}

void CDisplacerWeaponContext::ReadData( const weapon_data_s &data )
{
	m_iMode = data.iuser1;
	m_flSpinTime = data.fuser1;
}

void CDisplacerWeaponContext::WriteData( weapon_data_s &data ) const
{
	data.iuser1 = m_iMode;
	data.fuser1 = m_flSpinTime;
}

void CDisplacerWeaponContext::UpdateTimers( float time )
{
	m_flSpinTime = Q_max( m_flSpinTime - time, -0.001f );
}

//
// barnacle grapple
//
CGrappleWeaponContext::CGrappleWeaponContext( std::unique_ptr<IWeaponLayer> &&layer ) :
	CAlienWeaponContext( std::move( layer ), WEAPON_GRAPPLE )
{
	m_iClip = -1;
}

int CGrappleWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	FillItemInfo( p, "weapon_grapple", 0, 3, 21, NULL, -1, WEAPON_NOCLIP, 0 );
	return 1;
}

bool CGrappleWeaponContext::Deploy()
{
	return DefaultDeploy( "models/v_bgrap.mdl", "models/p_bgrap.mdl", BGRAPPLE_UP, "gauss" );
}

void CGrappleWeaponContext::Holster()
{
#ifndef CLIENT_DLL
	static_cast<CGrapple *>( m_pLayer->GetWeaponEntity( ))->Release();
#endif
	m_pLayer->SetPlayerNextAttackTime( Now( 0.5f ));
	SendWeaponAnim( BGRAPPLE_DOWN );
}

void CGrappleWeaponContext::PrimaryAttack()
{
#ifndef CLIENT_DLL
	static_cast<CGrapple *>( m_pLayer->GetWeaponEntity( ))->Attack();
#endif
}

void CGrappleWeaponContext::WeaponIdle()
{
#ifndef CLIENT_DLL
	static const idle_t IDLE[] = { { BGRAPPLE_LONGIDLE, 0.5f, 10.0f }, { BGRAPPLE_BREATHE, 0.45f, 2.566f }, { BGRAPPLE_COUGH, 0.05f, 4.6f } };
	CGrapple *grapple = static_cast<CGrapple *>( m_pLayer->GetWeaponEntity( ));
	if( m_flTimeWeaponIdle > Now( ))
		return;
	if( grapple->IsActive( ))
	{
		grapple->Release();
		return;
	}
	grapple->Ready();
	if( PlayIdle( IDLE, 3 ))
		Player()->EmitSoundScript( "Grapple.Cough" );
#endif
}
