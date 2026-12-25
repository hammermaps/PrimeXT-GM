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


// The minigun. Ported from halflife-featureful.

#include "minigun.h"
#include "weaponinfo.h"
#include "const.h"

#ifndef CLIENT_DLL
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#else
#define LOUD_GUN_VOLUME		0
#define NORMAL_GUN_FLASH	0
#endif

enum minigun_e
{
	MINIGUN_IDLE = 0,
	MINIGUN_IDLE2,
	MINIGUN_GENTLEIDLE,
	MINIGUN_STILLIDLE,
	MINIGUN_DRAW,
	MINIGUN_HOLSTER,
	MINIGUN_SPINUP,
	MINIGUN_SPINDOWN,
	MINIGUN_SPINIDLE,
	MINIGUN_SPINFIRE,
};

static const float SPIN_UP_TIME = 1.0f;
static const float SPIN_DOWN_TIME = 2.0f;

static gun_params_t MakeMinigun()
{
	gun_params_t p = {};
	p.name = "weapon_minigun";
	p.id = WEAPON_MINIGUN;
	p.slot = 3;
	p.position = 7;
	p.weight = 15;
	p.ammo = "556";
	p.maxCarry = _556_MAX_CARRY;
	p.maxClip = WEAPON_NOCLIP;
	p.viewModel = "models/v_minigun.mdl";
	p.worldModel = "models/w_minigun.mdl";
	p.playerModel = "models/p_minigunidle.mdl";
	p.animExt = "mp5";
	p.drawAnim = MINIGUN_DRAW;
	p.holsterAnim = MINIGUN_HOLSTER;
	p.idle[0] = { MINIGUN_GENTLEIDLE, 0.85f, 6.2f };
	p.idle[1] = { MINIGUN_IDLE, 0.1f, 6.2f };
	p.idle[2] = { MINIGUN_IDLE2, 0.05f, 6.2f };
	p.fireAnims[0] = MINIGUN_SPINFIRE;
	p.numFireAnims = 1;
	p.fireLastAnim = -1;
	p.fireSound = "hassault/hw_shoot2.wav";
	p.minVolume = 1.0f;
	p.minPitch = 94;
	p.maxPitch = 109;
	p.damage = "plr_556_bullet";
	p.bulletType = BULLET_PLAYER_556;
	p.normal = { 0.03490f, 0.04f };	// 4 degrees
	p.alt = p.normal;
	p.multiplayerSpread = 1.0f;
	p.autoaim = AUTOAIM_5DEGREES;
	p.volume = LOUD_GUN_VOLUME;
	p.flash = NORMAL_GUN_FLASH;
	p.punchPitch[0] = -1.0f;	// shakes around the middle: at 25 shots a second a kick would add up
	p.punchPitch[1] = 1.0f;
	p.punchYaw[0] = -0.65f;
	p.punchYaw[1] = 0.65f;
	p.fireIdle = 0.2f;
	p.shells[0] = "models/saw_shell.mdl";
	p.shellOffset = Vector( 14, 4, -12 );
	p.reloadAnim = p.reloadEmptyAnim = p.endReloadAnim = -1;
	return p;
}

const gun_params_t g_minigunParams = MakeMinigun();

CMinigunWeaponContext::CMinigunWeaponContext( std::unique_ptr<IWeaponLayer> &&layer ) :
	CGunWeaponContext( std::move( layer ), g_minigunParams )
{
	m_iClip = -1;
	m_iDefaultAmmo = 200;
}

int CMinigunWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	CGunWeaponContext::GetItemInfo( p );
	p->iMaxClip = WEAPON_NOCLIP;
	return 1;
}

bool CMinigunWeaponContext::HasRound() const
{
	return m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType ) > 0;
}

void CMinigunWeaponContext::SpendRound()
{
	m_pLayer->SetPlayerAmmo( m_iPrimaryAmmoType, m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType ) - 1 );
}

void CMinigunWeaponContext::Sound( const char *script )
{
#ifndef CLIENT_DLL
	m_pLayer->GetWeaponEntity()->m_pPlayer->EmitSoundScript( script );
#endif
}

// the player carries it slowly, and even slower while the barrels turn
void CMinigunWeaponContext::SetSpeed( float factor )
{
#ifndef CLIENT_DLL
	g_engfuncs.pfnSetClientMaxspeed( m_pLayer->GetWeaponEntity()->m_pPlayer->edict(), factor * CVAR_GET_FLOAT( "sv_maxspeed" ));
#endif
}

bool CMinigunWeaponContext::Deploy()
{
	m_iLaserActive = STOPPED;
	if( !CGunWeaponContext::Deploy( ))
		return false;
	SetSpeed( 0.6f );
	return true;
}

void CMinigunWeaponContext::Holster()
{
	m_iLaserActive = STOPPED;
	SetSpeed( 0.0f );
	CGunWeaponContext::Holster();
}

bool CMinigunWeaponContext::SpinUp()
{
	if( m_iLaserActive != STOPPED )
		return false;

	m_iLaserActive = SPINNING_UP;
	SendWeaponAnim( MINIGUN_SPINUP );
	Sound( "Minigun.SpinUp" );
	SetSpeed( 0.4f );
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( SPIN_UP_TIME );
	m_flNextSecondaryAttack = m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + SPIN_UP_TIME;
	return true;
}

void CMinigunWeaponContext::Turn()
{
	const float now = m_pLayer->GetWeaponTimeBase( UsePredicting( ));
	if( m_iLaserActive != TURNING )
	{
		m_iLaserActive = TURNING;
		SendWeaponAnim( MINIGUN_SPINIDLE );
		Sound( "Minigun.Spin" );	// a looped sound
	}
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( 0.2f );
	m_flNextSecondaryAttack = now + 0.2f;
	m_flTimeWeaponIdle = now + 0.3f;
}

void CMinigunWeaponContext::PrimaryAttack()
{
	if( SpinUp( ))
		return;

	if( !HasRound() || m_pLayer->GetPlayerWaterlevel() == 3 )
	{
		Turn();
		return;
	}

	m_iLaserActive = FIRING;
	CGunWeaponContext::PrimaryAttack();
	m_flNextSecondaryAttack = m_flNextPrimaryAttack;
}

void CMinigunWeaponContext::SecondaryAttack()
{
	if( m_pLayer->CheckPlayerButtonFlag( IN_ATTACK ) && CanAttack( m_flNextPrimaryAttack ) && HasRound( ))
		PrimaryAttack();	// firing has priority
	else if( !SpinUp( ))
		Turn();
}

void CMinigunWeaponContext::WeaponIdle()
{
	ResetEmptySound();

	if( m_flTimeWeaponIdle > m_pLayer->GetWeaponTimeBase( UsePredicting( )))
		return;

	if( m_iLaserActive == STOPPED )
	{
		CGunWeaponContext::WeaponIdle();
		return;
	}

	m_iLaserActive = STOPPED;
	SendWeaponAnim( MINIGUN_SPINDOWN );
	Sound( "Minigun.SpinDown" );
	SetSpeed( 0.6f );
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( SPIN_DOWN_TIME );
	m_flNextSecondaryAttack = m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + SPIN_DOWN_TIME;
}
