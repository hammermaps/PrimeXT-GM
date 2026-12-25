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

#include "func_illusionary.h"

LINK_ENTITY_TO_CLASS(func_illusionary, CFuncIllusionary);

void CFuncIllusionary::Spawn(void)
{
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT; // always solid_not 
	SET_MODEL(edict(), GetModel());

	// I'd rather eat the network bandwidth of this than figure out how to save/restore
	// these entities after they have been moved to the client, or respawn them ala Quake
	// Perhaps we can do this in deathmatch only.
	// MAKE_STATIC( edict() );
}

// a fake wall that can be switched off, flag 1 starts it switched off
class CFuncIllusionaryToggle : public CFuncIllusionary
{
	DECLARE_CLASS( CFuncIllusionaryToggle, CFuncIllusionary );
public:
	void Spawn( void ) override
	{
		BaseClass::Spawn();
		if( FBitSet( pev->spawnflags, BIT( 0 )))
			SetBits( pev->effects, EF_NODRAW );
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		const bool on = !FBitSet( pev->effects, EF_NODRAW );
		if( !ShouldToggle( useType, on ))
			return;
		if( on )
			SetBits( pev->effects, EF_NODRAW );
		else
			ClearBits( pev->effects, EF_NODRAW );
	}

	STATE GetState( void ) override { return FBitSet( pev->effects, EF_NODRAW ) ? STATE_OFF : STATE_ON; }
};
LINK_ENTITY_TO_CLASS( func_illusionary_toggle, CFuncIllusionaryToggle );
