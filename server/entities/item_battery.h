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
#include "weapons.h"
#include "player.h"
#include "skill.h"
#include "items.h"
#include "user_messages.h"

class CItemBattery : public CItem
{
	DECLARE_CLASS( CItemBattery, CItem );
public:
	void Spawn( void );
	void Precache( void );
	BOOL MyTouch( CBasePlayer *pPlayer );
	bool IsUsefulFor( CBasePlayer *pPlayer ) override { return BaseClass::IsUsefulFor( pPlayer ) && pPlayer->pev->armorvalue < pPlayer->MaxArmor(); }

protected:
	virtual const char *DefaultModel( void ) const { return "models/w_battery.mdl"; }
	virtual float Capacity( void ) const;
	virtual bool ReportsArmor( void ) const { return true; }	// the suit tells the new level
};

class CItemArmorVest : public CItemBattery
{
	const char *DefaultModel( void ) const { return "models/barney_vest.mdl"; }
	float Capacity( void ) const { return 60; }
	bool ReportsArmor( void ) const { return false; }
};

class CItemHelmet : public CItemBattery
{
	const char *DefaultModel( void ) const { return "models/barney_helmet.mdl"; }
	float Capacity( void ) const { return 40; }
	bool ReportsArmor( void ) const { return false; }
};

class CItemShard : public CItemBattery
{
	float Capacity( void ) const { return 5; }
};
