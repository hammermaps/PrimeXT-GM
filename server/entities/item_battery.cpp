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
#include "item_battery.h"
#include "entity_sounds.h"

LINK_ENTITY_TO_CLASS( item_battery, CItemBattery );
LINK_ENTITY_TO_CLASS( item_armorvest, CItemArmorVest );
LINK_ENTITY_TO_CLASS( item_helmet, CItemHelmet );
LINK_ENTITY_TO_CLASS( item_shard, CItemShard );

void CItemBattery::Spawn( void )
{ 
	Precache( );
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : DefaultModel( ));
	CItem::Spawn( );
}

void CItemBattery::Precache( void )
{
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : DefaultModel( ));

	if (pev->noise)
		PRECACHE_SOUND( (char*)STRING(pev->noise) ); //LRC
	else
		PrecacheSoundScript( "Battery.Pickup", SOUND_ITEM_PICKUP );
}

float CItemBattery::Capacity( void ) const
{
	return gSkillData.batteryCapacity;
}

BOOL CItemBattery::MyTouch( CBasePlayer *pPlayer )
{
	if( pPlayer->pev->deadflag != DEAD_NO || !pPlayer->HasWeapon( WEAPON_SUIT ) || pPlayer->pev->armorvalue >= pPlayer->MaxArmor( ))
		return FALSE;

	// the key "health" is the amount
	pPlayer->TakeArmor( pev->health > 0.0f ? pev->health : Capacity( ));

	if (pev->noise) EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, STRING(pev->noise), 1, ATTN_NORM ); //LRC
	else PlayPickupSound( pPlayer, "Battery.Pickup" );
	pPlayer->NotifyPickup( GetClassname( ));
	if( ReportsArmor( ))
		pPlayer->ReportArmor();
	return TRUE;
}
