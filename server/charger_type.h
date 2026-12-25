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
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "entity_sounds.h"

// What a charger gives. Shared by the brushes (func_healthcharger, func_recharge) and the
// animated models (item_healthcharger, item_recharge).
struct charger_type_t
{
	sound_script_default_t	deny, start, loop, recharge;
	const char	*rateSkill;	// amount in 0.1 seconds

	int	(*Capacity)( void );
	float	(*RechargeTime)( void );	// 0: never
	bool	(*IsAllowed)( CBasePlayer *player );
	float	(*Missing)( CBasePlayer *player );
	void	(*Give)( CBasePlayer *player, float amount );

	void Precache( void ) const;
	int Charge( CBasePlayer *player, int juice ) const;	// returns how much it took, 0 if the player needs nothing
};

extern const charger_type_t g_healthCharger, g_suitCharger;
