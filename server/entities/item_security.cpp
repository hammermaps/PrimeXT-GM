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

#include "item_security.h"
#include "entity_sounds.h"
#include "key_reader.h"
#include "player_inventory.h"

LINK_ENTITY_TO_CLASS( item_security, CItemSecurity );

void CItemSecurity::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), FStringNull( pev->model ) ? "models/w_security.mdl" : STRING( pev->model ));
	CItem::Spawn();
}

void CItemSecurity::Precache( void )
{
	PRECACHE_MODEL( FStringNull( pev->model ) ? "models/w_security.mdl" : STRING( pev->model ));
	if( !FStringNull( pev->noise ))
		PRECACHE_SOUND( STRING( pev->noise ));
}

void CItemSecurity::KeyValue( KeyValueData *pkvd )
{
	if( !ReadStringKey( pkvd, "hudname", pev->netname ))
		BaseClass::KeyValue( pkvd );
}

BOOL CItemSecurity::MyTouch( CBasePlayer *pPlayer )
{
	pPlayer->m_rgItems[ITEM_SECURITY] += 1;
	if( !FStringNull( pev->netname ))
		pPlayer->NotifyPickup( STRING( pev->netname ));
	Announce( pPlayer );
	return TRUE;
}

void CItemSecurity::Announce( CBasePlayer *pPlayer )
{
	if( !FStringNull( pev->noise ))
		EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, STRING( pev->noise ), VOL_NORM, ATTN_NORM );
	if( !FStringNull( pev->message ))
		UTIL_ShowMessage( STRING( pev->message ), pPlayer );
}

// gives an item of the inventory, templates/inventory.json tells how it looks
class CItemPickup : public CItemSecurity
{
	DECLARE_CLASS( CItemPickup, CItemSecurity );
public:
	void KeyValue( KeyValueData *pkvd );
	void Precache( void );
	BOOL MyTouch( CBasePlayer *pPlayer );
	bool IsUsefulFor( CBasePlayer *pPlayer ) override { return BaseClass::IsUsefulFor( pPlayer ) && !FStringNull( pev->netname ) && pPlayer->CanHaveInventoryItem( STRING( pev->netname )); }
};

LINK_ENTITY_TO_CLASS( item_pickup, CItemPickup );

void CItemPickup::KeyValue( KeyValueData *pkvd )
{
	if( ReadStringKey( pkvd, "item_name", pev->netname ))
	{
		// the template must be known before Spawn; ent_template of the map wins
		const inventory_item_t *item = g_inventorySet.Find( pkvd->szValue );
		if( item && !item->pickupTemplate.empty() && FStringNull( m_iszTemplate ))
			m_iszTemplate = ALLOC_STRING( item->pickupTemplate.c_str( ));
	}
	else if( !ReadKey( pkvd, "count", pev->impulse ))
		BaseClass::KeyValue( pkvd );
}

void CItemPickup::Precache( void )
{
	if( FStringNull( pev->netname ))
		ALERT( at_warning, "%s \"%s\" has no item_name\n", GetClassname(), GetTargetname( ));
	BaseClass::Precache();
	PrecacheSoundScript( "Inventory.Pickup", SOUND_ITEM_PICKUP );
}

BOOL CItemPickup::MyTouch( CBasePlayer *pPlayer )
{
	if( pPlayer->pev->deadflag != DEAD_NO || FStringNull( pev->netname )
		|| pPlayer->GiveInventoryItem( pev->netname, Q_max( pev->impulse, 1 )) < INVENTORY_ITEM_GIVEN )
		return FALSE;

	if( FStringNull( pev->noise ))
		PlayPickupSound( pPlayer, "Inventory.Pickup" );
	Announce( pPlayer );
	return TRUE;
}
