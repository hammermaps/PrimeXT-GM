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
#include "items.h"

// Things that the suit uses by itself when they are needed.
class CItemCanister : public CItem
{
	DECLARE_CLASS( CItemCanister, CItem );
public:
	void Spawn( void );
	void Precache( void );
	BOOL MyTouch( CBasePlayer *pPlayer );

protected:
	virtual const char *DefaultModel( void ) const = 0;
	virtual const char *PickupSound( void ) const = 0;	// name of the sound script
	virtual int &Count( CBasePlayer *pPlayer ) const = 0;
	virtual void Report( CBasePlayer *pPlayer ) {}
};
