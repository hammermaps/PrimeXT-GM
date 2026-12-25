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

#pragma once
#include "weapon_context.h"
#include "weapon_layer.h"
#include <memory>

// Weapons of Opposing Force that shoot projectiles or work on the server only

#define WEAPON_GRAPPLE			16
#define WEAPON_DISPLACER		20
#define WEAPON_SHOCKRIFLE		22
#define WEAPON_SPORELAUNCHER	23

// bparam1 of events/alien_weapon.sc
enum alien_weapon_effect_e
{
	ALIEN_EFFECT_FIRE = 0,
	ALIEN_EFFECT_SPIN		// the displacer charges
};

class CAlienWeaponContext : public CBaseWeaponContext
{
public:
	explicit CAlienWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, int id );

protected:
	struct idle_t { int anim; float chance; float time; };

	void FillItemInfo( ItemInfo *p, const char *name, int slot, int position, int weight, const char *ammo, int maxAmmo, int maxClip, int flags ) const;
	bool PlayIdle( const idle_t *idle, int count );	// true for the last one of the list
	void PlaybackEffect( int effect );
	float Now( float delay = 0.0f ) { return m_pLayer->GetWeaponTimeBase( UsePredicting( )) + delay; }
	void BlockAttacks( float time ) { m_flNextPrimaryAttack = m_flNextSecondaryAttack = Now( time ); }
#ifndef CLIENT_DLL
	class CBasePlayer *Player();
	// The offset is forward, right, up. The projectile flies to what the crosshair shows.
	void Launch( const char *projectile, const Vector &offset );
#endif

private:
	uint16_t m_usEffect;
};

class CShockRifleWeaponContext : public CAlienWeaponContext
{
public:
	explicit CShockRifleWeaponContext( std::unique_ptr<IWeaponLayer> &&layer );

	int iItemSlot() override { return 4; }
	int GetItemInfo( ItemInfo *p ) const override;
	bool CanDeploy() override { return true; }	// charges in the hand
	bool Deploy() override;
	void Holster() override;
	void PrimaryAttack() override;
	void WeaponIdle() override;
	void Recharge();	// server only

private:
	float m_flRechargeTime;
};

class CSporeLauncherWeaponContext : public CAlienWeaponContext
{
public:
	explicit CSporeLauncherWeaponContext( std::unique_ptr<IWeaponLayer> &&layer );

	int iItemSlot() override { return 4; }
	int GetItemInfo( ItemInfo *p ) const override;
	bool Deploy() override;
	void Holster() override;
	void PrimaryAttack() override { Fire( false ); }
	void SecondaryAttack() override { Fire( true ); }
	void Reload() override;
	void WeaponIdle() override;

private:
	void Fire( bool bouncy );
	int ClipSize() const { return m_iMaxClip > 0 ? m_iMaxClip : 5; }
};

class CDisplacerWeaponContext : public CAlienWeaponContext
{
public:
	explicit CDisplacerWeaponContext( std::unique_ptr<IWeaponLayer> &&layer );

	int iItemSlot() override { return 4; }
	int GetItemInfo( ItemInfo *p ) const override;
	bool Deploy() override;
	void Holster() override;
	void PrimaryAttack() override { SpinUp( MODE_BALL ); }
	void SecondaryAttack() override { SpinUp( MODE_TELEPORT ); }
	void WeaponIdle() override;
	bool ShouldWeaponIdle() override { return m_iMode != MODE_NONE; }	// fires by itself when it is charged
	void ReadData( const weapon_data_s &data ) override;
	void WriteData( weapon_data_s &data ) const override;
	void UpdateTimers( float time ) override;

private:
	enum mode_e { MODE_NONE = 0, MODE_BALL, MODE_TELEPORT };

	void SpinUp( mode_e mode );
	void StopSpin();

	int		m_iMode;
	float	m_flSpinTime;	// until it fires
};

// Everything but drawing and putting away happens on the server, see weapon_grapple.cpp.
// The client shows the animations the server sends.
class CGrappleWeaponContext : public CAlienWeaponContext
{
public:
	explicit CGrappleWeaponContext( std::unique_ptr<IWeaponLayer> &&layer );

	int iItemSlot() override { return 1; }
	int GetItemInfo( ItemInfo *p ) const override;
	bool Deploy() override;
	void Holster() override;
	void PrimaryAttack() override;
	void WeaponIdle() override;
};

enum bgrapple_e
{
	BGRAPPLE_BREATHE = 0,
	BGRAPPLE_LONGIDLE,
	BGRAPPLE_SHORTIDLE,
	BGRAPPLE_COUGH,
	BGRAPPLE_DOWN,
	BGRAPPLE_UP,
	BGRAPPLE_FIRE,
	BGRAPPLE_FIREWAITING,
	BGRAPPLE_FIREREACHED,
	BGRAPPLE_FIRETRAVEL,
	BGRAPPLE_FIRERELEASE
};
