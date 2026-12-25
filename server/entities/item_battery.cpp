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
#include "game_features.h"
#include "entity_sounds.h"

LINK_ENTITY_TO_CLASS(item_battery, CItemBattery);

void CItemBattery::Spawn( void )
{ 
	Precache( );
	if (pev->model)
		SET_MODEL(ENT(pev), STRING(pev->model)); //LRC
	else
		SET_MODEL(ENT(pev), "models/w_battery.mdl");
	CItem::Spawn( );
}

void CItemBattery::Precache( void )
{
	if (pev->model)
		PRECACHE_MODEL((char*)STRING(pev->model)); //LRC
	else
		PRECACHE_MODEL ("models/w_battery.mdl");

	if (pev->noise)
		PRECACHE_SOUND( (char*)STRING(pev->noise) ); //LRC
	else
		PrecacheSoundScript( "Battery.Pickup", SOUND_ITEM_PICKUP );
}

BOOL CItemBattery::MyTouch( CBasePlayer *pPlayer )
{
	if ( pPlayer->pev->deadflag != DEAD_NO )
	{
		return FALSE;
	}

	if ((pPlayer->pev->armorvalue < g_features.player_maxarmor) && pPlayer->HasWeapon( WEAPON_SUIT ))
	{
		int pct;
		char szcharge[64];

		pPlayer->pev->armorvalue += gSkillData.batteryCapacity;
		pPlayer->pev->armorvalue = Q_min(pPlayer->pev->armorvalue, g_features.player_maxarmor);

		if (pev->noise) EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, STRING(pev->noise), 1, ATTN_NORM ); //LRC
		else pPlayer->EmitSoundScript( "Battery.Pickup" );

		MESSAGE_BEGIN( MSG_ONE, gmsgItemPickup, NULL, pPlayer->pev );
			WRITE_STRING( STRING(pev->classname) );
		MESSAGE_END();

			
		// Suit reports new power level
		// For some reason this wasn't working in release build -- round it.
		pct = (int)( (float)(pPlayer->pev->armorvalue * 100.0) / g_features.player_maxarmor + 0.5);
		pct = (pct / 5);
		if (pct > 0)
			pct--;
		
		sprintf( szcharge,"!HEV_%1dP", pct );
			
		//EMIT_SOUND_SUIT(ENT(pev), szcharge);
		pPlayer->SetSuitUpdate(szcharge, FALSE, SUIT_NEXT_IN_30SEC);
		return TRUE;		
	}
	return FALSE;
}