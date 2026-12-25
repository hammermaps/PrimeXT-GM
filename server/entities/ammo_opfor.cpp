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

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"

// boxes for the M249 and the sniper rifle
template<const char *const &Model, const char *const &Ammo, int Amount, int MaxCarry>
class CSimpleAmmo : public CBasePlayerAmmo
{
	DECLARE_CLASS( CSimpleAmmo, CBasePlayerAmmo );
public:
	void Spawn() override
	{
		Precache();
		SET_MODEL( edict(), Model );
		CBasePlayerAmmo::Spawn();
	}
	void Precache() override { PRECACHE_MODEL( Model ); }
	BOOL AddAmmo( CBaseEntity *pOther ) override
	{
		if( pOther->GiveAmmo( Amount, const_cast<char *>( Ammo ), MaxCarry ) == -1 )
			return FALSE;
		EmitSoundScript( "Ammo.Pickup" );
		return TRUE;
	}
};

static const char *const MODEL_556 = "models/w_saw_clip.mdl";
static const char *const NAME_556 = "556";
static const char *const MODEL_762 = "models/w_m40a1clip.mdl";
static const char *const NAME_762 = "762";

using CM249Ammo = CSimpleAmmo<MODEL_556, NAME_556, 50, _556_MAX_CARRY>;
using CSniperAmmo = CSimpleAmmo<MODEL_762, NAME_762, 5, _762_MAX_CARRY>;
LINK_ENTITY_TO_CLASS( ammo_556, CM249Ammo );
LINK_ENTITY_TO_CLASS( ammo_762, CSniperAmmo );
