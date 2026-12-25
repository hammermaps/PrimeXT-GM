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

#define WEAPON_MEDKIT		29
#define MEDICINE_MAX_CARRY	100

#ifndef CLIENT_DLL
class CBaseEntity;
#endif

// heals an ally in front of the player with the primary attack and the player with the secondary one.
// Only the server knows whom it can heal, so the client predicts nothing but the idle animations.
class CMedkitWeaponContext : public CBaseWeaponContext
{
public:
	explicit CMedkitWeaponContext( std::unique_ptr<IWeaponLayer> &&layer );

	int iItemSlot() override { return 1; }
	int GetItemInfo( ItemInfo *p ) const override;
	void PrimaryAttack() override;
	void SecondaryAttack() override;
	bool Deploy() override;
	void Holster() override;
	void ItemPostFrame() override;
	void WeaponIdle() override;
	void ReadData( const weapon_data_s &data ) override;
	void WriteData( weapon_data_s &data ) const override;
	void UpdateTimers( float time ) override;

private:
#ifndef CLIENT_DLL
	CBaseEntity *FindPatient( float range );
	void Animate( int anim );
	void Heal();
#endif
	int		m_iHealing = 0;	// 1: somebody else, 2: the player
	float	m_flHealTime = 0.0f;	// until the medicine takes effect
};
