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

#define WEAPON_EAGLE		17
#define WEAPON_M249			19
#define WEAPON_SNIPERRIFLE	24

// a gun whose behavior is described by numbers only
struct gun_params_t
{
	enum alt_mode_t { ALT_NONE, ALT_LASER, ALT_ZOOM };

	struct idle_t { int anim; float chance; float time; };	// the chances of a list add up to 1
	struct mode_t
	{
		float	spread;		// standing
		float	cycle;		// seconds between two shots
	};

	const char	*name;
	int			id, slot, position, weight;
	const char	*ammo;
	int			maxCarry, maxClip;
	const char	*viewModel, *worldModel, *playerModel, *animExt;
	int			drawAnim, holsterAnim;

	idle_t		idle[3];
	idle_t		idleAlt[2];		// empty: as idle. ALT_LASER while the laser is on, ALT_ZOOM with an empty clip

	int			fireAnims[3], numFireAnims;
	int			fireLastAnim;	// -1: the same
	const char	*fireSound;
	float		minVolume;
	int			minPitch, maxPitch;
	const char	*damage;		// skill value
	int			bulletType;
	mode_t		normal, alt;
	float		spreadDucking, spreadMoving;	// 0: as standing
	float		multiplayerSpread;	// factor
	float		autoaim;
	int			volume, flash;
	float		punchPitch[2], punchYaw[2];
	float		push;			// speed that pushes the player back
	float		fireIdle;		// seconds without idle animations after a shot, 0: 10 to 15

	const char	*shells[2];		// models of the brass, in turns
	Vector		shellOffset;	// forward, right, up

	int			reloadAnim, reloadEmptyAnim;
	float		reloadTime;
	int			endReloadAnim;	// second part of the reload, -1: none
	bool		endReloadAlways;	// false: only after the clip was empty
	float		endReloadTime;

	alt_mode_t	altMode;
	int			(*body)( int clip );	// body group of the view model
};

extern const gun_params_t g_eagleParams;
extern const gun_params_t g_m249Params;
extern const gun_params_t g_sniperParams;
const gun_params_t *GunParams( int weaponId );

class CLaserSpot;

class CGunWeaponContext : public CBaseWeaponContext
{
public:
	CGunWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, const gun_params_t &params );

	int iItemSlot() override { return m_params.slot + 1; }
	int GetItemInfo( ItemInfo *p ) const override;
	void PrimaryAttack() override;
	void SecondaryAttack() override;
	bool Deploy() override;
	void Holster() override;
	void Reload() override;
	void WeaponIdle() override;
	bool ShouldWeaponIdle() override { return m_fInSpecialReload != 0; }	// the second part of a reload does not wait for the buttons
	int ViewModelBody() override { return m_params.body ? m_params.body( m_iClip ) : 0; }
	void ReadData( const weapon_data_s &data ) override;
	void WriteData( weapon_data_s &data ) const override;
	void UpdateSpot();		// server only

	const gun_params_t &m_params;
	int m_iLaserActive;

protected:
	// a shot takes from the clip, unless a gun is fed otherwise
	virtual bool HasRound() const { return m_iClip > 0; }
	virtual void SpendRound() { m_iClip--; }

private:
	void Animate( int anim );
	void Zoom( bool on );
	void RemoveSpot();
	float Spread() const;

	uint16_t m_usFire;
#ifndef CLIENT_DLL
	CLaserSpot *m_pSpot;
#endif
};
