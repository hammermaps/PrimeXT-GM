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

#define WEAPON_CAMERA		30
#define WEAPON_RADIO		31
#define WEAPON_BLOWTORCH	32
#define WEAPON_TOOL			33

#ifndef CLIENT_DLL
class CBaseEntity;
#endif

// a tool works only inside a trigger_usetool that names it
struct tool_params_t
{
	const char	*name;
	int			id, position;
	const char	*viewModel, *worldModel, *playerModel, *animExt;
	const char	*icon;			// HUD sprite shown inside a zone
	int			drawAnim, useAnim, holsterAnim;	// -1: none
	int			idleAnim[2];
	float		idleTime[2];
	float		deployTime, cycle, holsterTime;
	float		delay;			// from the use until the zone reacts
	bool		burns;			// hurts what is in front as long as it is used
};

const tool_params_t *ToolParams( int weaponId );

// Only the server knows the zones, so the client predicts nothing but the idle animations.
class CToolWeaponContext : public CBaseWeaponContext
{
public:
	CToolWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, const tool_params_t &params );

	int iItemSlot() override { return 5; }
	int GetItemInfo( ItemInfo *p ) const override;
	void PrimaryAttack() override;
	bool Deploy() override;
	void Holster() override;
	void ItemPostFrame() override;
	void WeaponIdle() override;
	void ReadData( const weapon_data_s &data ) override;
	void WriteData( weapon_data_s &data ) const override;
	void UpdateTimers( float time ) override;

	const tool_params_t &m_params;

private:
#ifndef CLIENT_DLL
	CBaseEntity *FindZone();
	void Animate( int anim );
	void Freeze( bool frozen );
	void ShowIcon( bool show );
	void Burn();
	void StopBurning();
#endif
	int		m_iWaiting = 0;		// the zone reacts when m_flUseTime has passed
	float	m_flUseTime = 0.0f;
	float	m_flBusyTime = 0.0f;	// the player cannot move
	bool	m_frozen = false;
	bool	m_icon = false;
	bool	m_burning = false;
	float	m_flBurnDamageTime = 0.0f;
};
