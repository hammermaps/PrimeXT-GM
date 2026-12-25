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

#include "item_antidote.h"
#include "entity_sounds.h"
#include "player_inventory.h"

void CItemCanister::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), FStringNull( pev->model ) ? DefaultModel() : STRING( pev->model ));
	CItem::Spawn();
}

void CItemCanister::Precache( void )
{
	PRECACHE_MODEL( FStringNull( pev->model ) ? DefaultModel() : STRING( pev->model ));
	if( !FStringNull( pev->noise ))
		PRECACHE_SOUND( STRING( pev->noise ));
	else
		PrecacheSoundScript( { PickupSound(), CHAN_ITEM, { "items/gunpickup4.wav" } } );
}

BOOL CItemCanister::MyTouch( CBasePlayer *pPlayer )
{
	const int limit = g_inventorySet.SpecialLimit( GetClassname( ));
	int &count = Count( pPlayer );
	if( pPlayer->pev->deadflag != DEAD_NO || ( limit > 0 && count >= limit ))
		return FALSE;

	count++;
	Report( pPlayer );
	if( !FStringNull( pev->noise ))
		EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, STRING( pev->noise ), VOL_NORM, ATTN_NORM );
	else
		PlayPickupSound( pPlayer, PickupSound( ));
	pPlayer->NotifyPickup( GetClassname( ));
	return TRUE;
}

class CItemAntidote : public CItemCanister
{
	const char *DefaultModel( void ) const { return "models/w_antidote.mdl"; }
	const char *PickupSound( void ) const { return "Antidote.Pickup"; }
	int &Count( CBasePlayer *pPlayer ) const { return pPlayer->m_rgItems[ITEM_ANTIDOTE]; }
	void Report( CBasePlayer *pPlayer ) { pPlayer->SetSuitUpdate( "!HEV_DET4", FALSE, SUIT_NEXT_IN_1MIN ); }
};

LINK_ENTITY_TO_CLASS( item_antidote, CItemAntidote );

// against radiation
class CItemRadiation : public CItemCanister
{
	const char *DefaultModel( void ) const { return "models/w_rad.mdl"; }
	const char *PickupSound( void ) const { return "Antirad.Pickup"; }
	int &Count( CBasePlayer *pPlayer ) const { return pPlayer->m_iRadcans; }
};

LINK_ENTITY_TO_CLASS( item_radiation, CItemRadiation );

// brings the player back to life
class CItemAdrenaline : public CItemCanister
{
	const char *DefaultModel( void ) const { return "models/w_adrenaline.mdl"; }
	const char *PickupSound( void ) const { return "Adrenaline.Pickup"; }
	int &Count( CBasePlayer *pPlayer ) const { return pPlayer->m_iAdrenalines; }
};

LINK_ENTITY_TO_CLASS( item_adrenaline, CItemAdrenaline );
