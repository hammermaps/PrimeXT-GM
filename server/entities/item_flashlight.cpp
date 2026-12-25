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
***/

#include "player_entity.h"
#include "items.h"
#include "entity_sounds.h"
#include "filesystem_utils.h"

#define FLASHLIGHT_MODEL	"models/w_flashlight.mdl"	// not in the data of Half-Life
#define UNKNOWN_ITEM_MODEL	"sprites/iunknown.spr"

// a light that works without the suit
class CItemFlashlight : public CItem
{
	DECLARE_CLASS( CItemFlashlight, CItem );
public:
	void Spawn( void )
	{
		Precache();
		SET_MODEL( edict(), Model( ));
		CItem::Spawn();
	}

	void Precache( void )
	{
		PRECACHE_MODEL( Model( ));
		PrecacheSoundScript( "Flashlight.Pickup", SOUND_ITEM_PICKUP );
	}

	BOOL MyTouch( CBasePlayer *pPlayer )
	{
		if( pPlayer->pev->deadflag != DEAD_NO || !Give( pPlayer ))
			return FALSE;
		pPlayer->NotifyPickup( GetClassname( ));
		PlayPickupSound( pPlayer, "Flashlight.Pickup" );
		return TRUE;
	}

protected:
	virtual bool Give( CBasePlayer *pPlayer )
	{
		if( pPlayer->HasFlashlight( ))
			return false;
		return pPlayer->m_bOwnFlashlight = true;
	}

	virtual const char *DefaultModel( void ) const { return fs::FileExists( FLASHLIGHT_MODEL ) ? FLASHLIGHT_MODEL : UNKNOWN_ITEM_MODEL; }

private:
	const char *Model( void ) const { return FStringNull( pev->model ) ? DefaultModel() : STRING( pev->model ); }
};

LINK_ENTITY_TO_CLASS( item_flashlight, CItemFlashlight );

class CItemNightVision : public CItemFlashlight
{
	bool Give( CBasePlayer *pPlayer )
	{
		if( pPlayer->m_bNightVision )
			return false;
		return pPlayer->m_bNightVision = true;
	}

	const char *DefaultModel( void ) const { return UNKNOWN_ITEM_MODEL; }
};

LINK_ENTITY_TO_CLASS( item_nvgs, CItemNightVision );
