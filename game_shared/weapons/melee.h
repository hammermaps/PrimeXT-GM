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

#define WEAPON_PIPEWRENCH	18
#define WEAPON_KNIFE		25

// a weapon that hits once with the primary attack and gets stronger the longer the secondary one is held
struct melee_params_t
{
	const char	*name;
	int			id, position;
	const char	*viewModel, *worldModel, *playerModel;
	int			drawAnim, holsterAnim;
	struct { int anim; float chance; float time; } idle[3];

	int			missAnims[3];
	int			hitAnims[3], numHitAnims;
	float		cycle, hitCycle;
	const char	*damage;		// skill value
	float		nextDamage;		// factor for further hits in a row

	int			windAnim, bigMissAnim, bigHitAnim;	// -1: as the miss
	float		windTime, bigCycle;
	const char	*bigDamage, *bigDamagePerSecond, *bigDamageMax;	// skill values
	float		bigPunch;		// degrees after a hit
	bool		bigDecal;

	const char	*missSounds[3];
	int			numMissSounds;
	const char	*bigMissSound;	// null: as the others
	const char	*sounds;		// prefix of the sound scripts HitBody, HitWall, BigHitBody
};

extern const melee_params_t g_pipeWrenchParams;
extern const melee_params_t g_knifeParams;
const melee_params_t *MeleeParams( int weaponId );

class CMeleeWeaponContext : public CBaseWeaponContext
{
public:
	CMeleeWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, const melee_params_t &params );

	int iItemSlot() override { return 1; }
	int GetItemInfo( ItemInfo *p ) const override;
	void PrimaryAttack() override;
	void SecondaryAttack() override;
	bool Deploy() override;
	void Holster() override;
	void WeaponIdle() override;
	void ReadData( const weapon_data_s &data ) override;
	void WriteData( weapon_data_s &data ) const override;
	void UpdateTimers( float time ) override;

	bool Swing( bool first );

	const melee_params_t &m_params;
	int		m_iWinding;
	float	m_flWindTime;	// starts with 0 and goes down

private:
	void PlaybackEvent( bool big );
#ifndef CLIENT_DLL
	bool Hit( bool big, float damage );
#endif

	int		m_iSwing;
	uint16_t m_usSwing;
};
