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
#include "player_inventory.h"

// Delivers a number about the player to the logic of the map.
class CPlayerCalcRatio : public CPointEntity
{
	DECLARE_CLASS( CPlayerCalcRatio, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd );
	bool CalcRatio( CBaseEntity *pLocus, float *result );

private:
	enum { HEALTH = 0, ARMOR, AMMO, AMMO_WITH_CLIPS, INVENTORY_ITEM, MAX_SPEED };

	bool CalcAmmo( CBasePlayer *pPlayer, float &value, float &maximum ) const;
};

LINK_ENTITY_TO_CLASS( player_calc_ratio, CPlayerCalcRatio );

void CPlayerCalcRatio::KeyValue( KeyValueData *pkvd )
{
	if( !ReadKey( pkvd, "calc_param", pev->impulse ) && !ReadKey( pkvd, "value_notion", pev->button )
		&& !ReadStringKey( pkvd, "ammo_name", pev->message ) && !ReadStringKey( pkvd, "item_name", pev->netname ))
		BaseClass::KeyValue( pkvd );
}

bool CPlayerCalcRatio::CalcAmmo( CBasePlayer *pPlayer, float &value, float &maximum ) const
{
	const int index = FStringNull( pev->message ) ? -1 : CBasePlayer::GetAmmoIndex( STRING( pev->message ));
	if( index < 0 )
	{
		ALERT( at_warning, "%s \"%s\": there is no ammo \"%s\"\n", GetClassname(), GetTargetname(), STRING( pev->message ));
		return false;
	}
	const char *name = CBaseWeaponContext::AmmoInfoArray[index].pszName;
	value = pPlayer->AmmoInventory( index );
	maximum = pPlayer->GetMaxAmmo( index );
	if( pev->impulse != AMMO_WITH_CLIPS )
		return true;

	for( CBasePlayerItem *pItem : pPlayer->m_rgpPlayerItems )
	{
		for( ; pItem; pItem = pItem->m_pNext )
		{
			const CBasePlayerWeapon *pWeapon = (CBasePlayerWeapon *)pItem->GetWeaponPtr();
			if( !pWeapon || pItem->iMaxClip() <= 0 || !pItem->pszAmmo1() || Q_stricmp( pItem->pszAmmo1(), name ))
				continue;
			value += Q_max( pWeapon->m_pWeaponContext->m_iClip, 0 );
			maximum += pItem->iMaxClip();
		}
	}
	return true;
}

bool CPlayerCalcRatio::CalcRatio( CBaseEntity *pLocus, float *result )
{
	CBasePlayer *pPlayer = UTIL_TargetPlayer( pLocus, false );
	if( !pPlayer )
		return false;

	float value = 0.0f, maximum = 0.0f;
	switch( pev->impulse )
	{
	case HEALTH:
		value = Q_max( pPlayer->pev->health, 0.0f );
		maximum = pPlayer->pev->max_health;
		break;
	case ARMOR:
		value = pPlayer->pev->armorvalue;
		maximum = pPlayer->MaxArmor();
		break;
	case AMMO:
	case AMMO_WITH_CLIPS:
		if( !CalcAmmo( pPlayer, value, maximum ))
			return false;
		break;
	case INVENTORY_ITEM:
		if( FStringNull( pev->netname ))
		{
			ALERT( at_warning, "%s \"%s\" has no item_name\n", GetClassname(), GetTargetname( ));
			return false;
		}
		value = pPlayer->InventoryCount( STRING( pev->netname ));
		// without a limit it is only known whether there are any
		if( const inventory_item_t *item = g_inventorySet.Find( STRING( pev->netname )))
			maximum = item->maxCount;
		maximum = maximum > 0.0f ? maximum : Q_max( value, 1.0f );
		break;
	case MAX_SPEED:
		value = pPlayer->GetOverriddenSpeed();
		maximum = pPlayer->GetBaseSpeed();
		break;
	default:
		ALERT( at_warning, "%s \"%s\": unknown calc_param %d\n", GetClassname(), GetTargetname(), pev->impulse );
		return false;
	}

	const bool isFraction = pev->button != 0;
	if( isFraction && maximum <= 0.0f )
		return false;
	*result = isFraction ? value / maximum : value;
	return true;
}
