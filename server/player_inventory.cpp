/*
player_inventory.cpp - things that the player carries for the logic of the map
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "player_inventory.h"
#include "entity_templates.h"
#include "filesystem_utils.h"

static const char *INVENTORY_FILE = "templates/inventory.json";
CInventorySet g_inventorySet;

static void Cmd_DumpInventory_f( void )
{
	for( const auto &[name, item] : g_inventorySet.Items( ))
		ALERT( at_console, "%s: at most %d, template \"%s\"\n", name.c_str(), item.maxCount, item.pickupTemplate.c_str( ));
	for( const char *name : { "item_antidote", "item_radiation", "item_adrenaline" } )
		ALERT( at_console, "%s: at most %d\n", name, g_inventorySet.SpecialLimit( name ));

	const CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex( 1 );
	if( !player )
		return;
	for( int i = 0; i < MAX_INVENTORY_ITEMS; i++ )
	{
		if( !FStringNull( player->m_iszInventoryItems[i] ))
			ALERT( at_console, "player: %d %s\n", player->m_iInventoryCounts[i], STRING( player->m_iszInventoryItems[i] ));
	}
	ALERT( at_console, "player: antidotes %d, radiation syringes %d, adrenaline %d, armor %g of %g, suppressed %d, speed %g\n",
		player->m_rgItems[ITEM_ANTIDOTE], player->m_iRadcans, player->m_iAdrenalines, player->pev->armorvalue, player->MaxArmor(),
		player->m_iSuppressed, player->GetOverriddenSpeed( ));
}

void Inventory_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "dump_inventory", Cmd_DumpInventory_f );
}

void Inventory_Load( void )
{
	g_inventorySet.Clear();

	std::vector<uint8_t> data;
	if( !fs::FileExists( INVENTORY_FILE ) || !fs::LoadFileToBuffer( INVENTORY_FILE, data ))
		return;

	config::ErrorList errors;
	g_inventorySet.Read( std::string_view( reinterpret_cast<const char *>( data.data( )), data.size( )), INVENTORY_FILE, errors );
	for( const std::string &message : errors.Messages( ))
		ALERT( at_error, "%s\n", message.c_str( ));
	if( !g_inventorySet.OwnTemplates().empty( ))
		EntityTemplates_Read( g_inventorySet.OwnTemplates(), INVENTORY_FILE );
}

static int MaxCount( const char *name )
{
	const inventory_item_t *item = g_inventorySet.Find( name );
	return item ? item->maxCount : 0;
}

int CBasePlayer::InventoryIndex( const char *name ) const
{
	for( int i = 0; i < MAX_INVENTORY_ITEMS; i++ )
	{
		if( !FStringNull( m_iszInventoryItems[i] ) && FStrEq( STRING( m_iszInventoryItems[i] ), name ))
			return i;
	}
	return -1;
}

int CBasePlayer::InventoryCount( const char *name ) const
{
	const int index = InventoryIndex( name );
	return index >= 0 ? m_iInventoryCounts[index] : 0;
}

bool CBasePlayer::CanHaveInventoryItem( const char *name ) const
{
	const int index = InventoryIndex( name );
	if( index >= 0 )
		return !MaxCount( name ) || m_iInventoryCounts[index] < MaxCount( name );
	for( string_t item : m_iszInventoryItems )
	{
		if( FStringNull( item ))
			return true;
	}
	return false;
}

int CBasePlayer::GiveInventoryItem( string_t name, int count, bool allowOverflow )
{
	if( FStringNull( name ) || count <= 0 )
		return INVENTORY_ITEM_NO_CHANGE;

	const int limit = MaxCount( STRING( name ));
	const int oldCount = InventoryCount( STRING( name ));
	if( limit && !allowOverflow && oldCount >= limit )
		return INVENTORY_ITEM_NONE_GIVEN_MAXCOUNT;

	const int result = SetInventoryItem( name, Q_min( oldCount + count, 32767 ), allowOverflow );
	return result == INVENTORY_ITEM_COUNT_CHANGED ? INVENTORY_ITEM_GIVEN : result;
}

int CBasePlayer::SetInventoryItem( string_t name, int count, bool allowOverflow )
{
	if( FStringNull( name ))
		return INVENTORY_ITEM_NO_CHANGE;

	int index = InventoryIndex( STRING( name ));
	const int oldCount = index >= 0 ? m_iInventoryCounts[index] : 0;
	const int limit = MaxCount( STRING( name ));
	const bool overflow = limit && count > limit && oldCount <= limit;
	if( limit && !allowOverflow )
		count = Q_min( count, limit );
	count = bound( 0, count, 32767 );

	if( index < 0 && count > 0 )
	{
		for( index = 0; index < MAX_INVENTORY_ITEMS && !FStringNull( m_iszInventoryItems[index] ); index++ );
		if( index == MAX_INVENTORY_ITEMS )
			return INVENTORY_ITEM_NONE_GIVEN_MAXITEMS;
	}
	if( count != oldCount )
	{
		m_iszInventoryItems[index] = count > 0 ? name : iStringNull;
		m_iInventoryCounts[index] = count;
	}
	if( overflow )
		return INVENTORY_ITEM_GIVEN_OVERFLOW;
	return count != oldCount ? INVENTORY_ITEM_COUNT_CHANGED : INVENTORY_ITEM_NO_CHANGE;
}

bool CBasePlayer::RemoveInventoryItem( const char *name, int count )
{
	const int index = InventoryIndex( name );
	if( index < 0 || count <= 0 )
		return false;
	SetInventoryItem( m_iszInventoryItems[index], m_iInventoryCounts[index] - count, true );
	return true;
}

void CBasePlayer::RemoveInventory( void )
{
	for( int i = 0; i < MAX_INVENTORY_ITEMS; i++ )
	{
		m_iszInventoryItems[i] = iStringNull;
		m_iInventoryCounts[i] = 0;
	}
}
