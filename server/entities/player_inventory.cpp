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

#define SF_PLAYER_INVENTORY_REMOVE_ON_FIRE	BIT( 0 )
#define SF_PLAYER_INVENTORY_OVERFLOW	BIT( 1 )	// more than the limit of the item

class CPlayerInventory : public CPointEntity
{
	DECLARE_CLASS( CPlayerInventory, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();

private:
	enum { OP_REMOVE = -1, OP_INPUT = 0, OP_GIVE, OP_SET };

	int	m_iOperation;
	int	m_iCount;
	string_t	m_iszOnCountChange;
	string_t	m_iszOnItemLimit;	// too many different items
	string_t	m_iszOnMaxCount;	// has already as many as possible
	string_t	m_iszOnOverflow;	// got less than wanted, or more than the limit
};

LINK_ENTITY_TO_CLASS( player_inventory, CPlayerInventory );

BEGIN_DATADESC( CPlayerInventory )
	DEFINE_KEYFIELD( m_iOperation, FIELD_INTEGER, "operation" ),
	DEFINE_KEYFIELD( m_iCount, FIELD_INTEGER, "count" ),
	DEFINE_KEYFIELD( m_iszOnCountChange, FIELD_STRING, "on_count_change" ),
	DEFINE_KEYFIELD( m_iszOnItemLimit, FIELD_STRING, "on_item_limit" ),
	DEFINE_KEYFIELD( m_iszOnMaxCount, FIELD_STRING, "on_max_count_limit" ),
	DEFINE_KEYFIELD( m_iszOnOverflow, FIELD_STRING, "on_count_overflow" ),
END_DATADESC()

void CPlayerInventory::KeyValue( KeyValueData *pkvd )
{
	if( !ReadStringKey( pkvd, "item_name", pev->message ) && !ReadKey( pkvd, "operation", m_iOperation ) && !ReadKey( pkvd, "count", m_iCount )
		&& !ReadStringKey( pkvd, "on_count_change", m_iszOnCountChange ) && !ReadStringKey( pkvd, "on_item_limit", m_iszOnItemLimit )
		&& !ReadStringKey( pkvd, "on_max_count_limit", m_iszOnMaxCount ) && !ReadStringKey( pkvd, "on_count_overflow", m_iszOnOverflow ))
		BaseClass::KeyValue( pkvd );
}

void CPlayerInventory::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator );
	if( !pPlayer )
		return;

	int operation = m_iOperation, count = m_iCount;
	if( operation == OP_INPUT )
	{
		operation = useType == USE_OFF ? OP_REMOVE : useType == USE_SET ? OP_SET : OP_GIVE;
		if( useType == USE_SET )
			count = (int)value;
	}

	if( FStringNull( pev->message ))
	{
		if( count <= 0 && operation != OP_GIVE )
			pPlayer->RemoveInventory();
		return;
	}

	const char *name = STRING( pev->message );
	const bool overflow = FBitSet( pev->spawnflags, SF_PLAYER_INVENTORY_OVERFLOW );
	const int oldCount = pPlayer->InventoryCount( name );
	int result = INVENTORY_ITEM_NO_CHANGE;
	switch( operation )
	{
	case OP_REMOVE: pPlayer->RemoveInventoryItem( name, count ); break;
	case OP_GIVE: result = pPlayer->GiveInventoryItem( pev->message, count, overflow ); break;
	case OP_SET: result = pPlayer->SetInventoryItem( pev->message, count, overflow ); break;
	}

	// the targets can remove this entity
	const string_t onChange = pPlayer->InventoryCount( name ) != oldCount ? m_iszOnCountChange : iStringNull;
	const string_t onResult = result == INVENTORY_ITEM_NONE_GIVEN_MAXITEMS ? m_iszOnItemLimit
		: result == INVENTORY_ITEM_NONE_GIVEN_MAXCOUNT ? m_iszOnMaxCount
		: result == INVENTORY_ITEM_GIVEN_OVERFLOW ? m_iszOnOverflow : iStringNull;
	if( FBitSet( pev->spawnflags, SF_PLAYER_INVENTORY_REMOVE_ON_FIRE ))
		UTIL_Remove( this );
	for( string_t target : { onChange, onResult } )
	{
		if( !FStringNull( target ))
			UTIL_FireTargets( STRING( target ), pActivator, this, USE_TOGGLE, 0 );
	}
}
