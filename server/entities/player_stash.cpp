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

#define SF_PLAYERSTASH_HIDE_PICKUPS	BIT( 1 )

// Keeps the things of the player until it is fired a second time.
class CPlayerStash : public CWeaponBox
{
	DECLARE_CLASS( CPlayerStash, CWeaponBox );
public:
	void KeyValue( KeyValueData *pkvd );
	void Precache( void ) {}
	void Spawn( void );
	void Touch( CBaseEntity *pOther ) {}
	void SetObjectCollisionBox( void ) { CBaseEntity::SetObjectCollisionBox(); }
	int ObjectCaps( void ) { return CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	STATE GetState( void ) { return m_bStashed ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	enum { POLICY_NONE = 0, POLICY_STASH, POLICY_COPY };	// a copy stays with the player, too

	void Stash( CBasePlayer *pPlayer );
	void StashWeapons( CBasePlayer *pPlayer );
	void Unstash( CBasePlayer *pPlayer );
	void UnstashWeapons( CBasePlayer *pPlayer );

	bool	m_bStashed;
	int	m_iWeaponsPolicy, m_iHealthPolicy, m_iArmorPolicy, m_iLightPolicy, m_iLongJumpPolicy, m_iInventoryPolicy, m_iSpecialPolicy;
	float	m_flHealth, m_flMaxHealth, m_flArmor, m_flMaxArmor;
	bool	m_bFlashlight, m_bNightVision, m_bLongJump;
	string_t	m_iszItems[MAX_INVENTORY_ITEMS];
	int	m_iItemCounts[MAX_INVENTORY_ITEMS];
	int	m_iAntidotes, m_iRadcans, m_iAdrenalines;
	string_t	m_iszOnStash, m_iszOnUnstash;
};

LINK_ENTITY_TO_CLASS( player_stash, CPlayerStash );

BEGIN_DATADESC( CPlayerStash )
	DEFINE_FIELD( m_bStashed, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_iWeaponsPolicy, FIELD_INTEGER, "weapons_policy" ),
	DEFINE_KEYFIELD( m_iHealthPolicy, FIELD_INTEGER, "health_policy" ),
	DEFINE_KEYFIELD( m_iArmorPolicy, FIELD_INTEGER, "armor_policy" ),
	DEFINE_KEYFIELD( m_iLightPolicy, FIELD_INTEGER, "light_policy" ),
	DEFINE_KEYFIELD( m_iLongJumpPolicy, FIELD_INTEGER, "longjump_policy" ),
	DEFINE_KEYFIELD( m_iInventoryPolicy, FIELD_INTEGER, "inventory_policy" ),
	DEFINE_KEYFIELD( m_iSpecialPolicy, FIELD_INTEGER, "special_item_policy" ),
	DEFINE_FIELD( m_flHealth, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxHealth, FIELD_FLOAT ),
	DEFINE_FIELD( m_flArmor, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxArmor, FIELD_FLOAT ),
	DEFINE_FIELD( m_bFlashlight, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bNightVision, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bLongJump, FIELD_BOOLEAN ),
	DEFINE_AUTO_ARRAY( m_iszItems, FIELD_STRING ),
	DEFINE_AUTO_ARRAY( m_iItemCounts, FIELD_INTEGER ),
	DEFINE_FIELD( m_iAntidotes, FIELD_INTEGER ),
	DEFINE_FIELD( m_iRadcans, FIELD_INTEGER ),
	DEFINE_FIELD( m_iAdrenalines, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_iszOnStash, FIELD_STRING, "trigger_on_stash" ),
	DEFINE_KEYFIELD( m_iszOnUnstash, FIELD_STRING, "trigger_on_unstash" ),
END_DATADESC()

void CPlayerStash::KeyValue( KeyValueData *pkvd )
{
	// a weapon box takes every other key for ammo
	if( !ReadKey( pkvd, "weapons_policy", m_iWeaponsPolicy ) && !ReadKey( pkvd, "health_policy", m_iHealthPolicy )
		&& !ReadKey( pkvd, "armor_policy", m_iArmorPolicy ) && !ReadKey( pkvd, "light_policy", m_iLightPolicy )
		&& !ReadKey( pkvd, "longjump_policy", m_iLongJumpPolicy ) && !ReadKey( pkvd, "inventory_policy", m_iInventoryPolicy )
		&& !ReadKey( pkvd, "special_item_policy", m_iSpecialPolicy )
		&& !ReadStringKey( pkvd, "trigger_on_stash", m_iszOnStash ) && !ReadStringKey( pkvd, "trigger_on_unstash", m_iszOnUnstash ))
		CBaseEntity::KeyValue( pkvd );
}

void CPlayerStash::Spawn( void )
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
}

void CPlayerStash::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator );
	if( !pPlayer || !CBaseEntity::ShouldToggle( useType, m_bStashed ))
		return;

	m_bStashed = !m_bStashed;
	if( m_bStashed )
		Stash( pPlayer );
	else
		Unstash( pPlayer );

	const string_t target = m_bStashed ? m_iszOnStash : m_iszOnUnstash;
	if( !FStringNull( target ))
		UTIL_FireTargets( STRING( target ), pPlayer, this, USE_TOGGLE, 0 );
}

void CPlayerStash::Stash( CBasePlayer *pPlayer )
{
	m_flHealth = pPlayer->pev->health;
	m_flMaxHealth = pPlayer->pev->max_health;
	if( m_iHealthPolicy == POLICY_STASH )
		pPlayer->pev->health = pPlayer->pev->max_health;

	m_flArmor = pPlayer->pev->armorvalue;
	m_flMaxArmor = pPlayer->MaxArmor();
	if( m_iArmorPolicy == POLICY_STASH )
		pPlayer->pev->armorvalue = 0;

	m_bFlashlight = pPlayer->HasFlashlight();
	m_bNightVision = pPlayer->m_bNightVision;
	if( m_iLightPolicy == POLICY_STASH )
		pPlayer->RemoveSuitLight();

	m_bLongJump = pPlayer->m_fLongJump != FALSE;
	if( m_iLongJumpPolicy == POLICY_STASH )
		pPlayer->SetLongJump( false );

	for( int i = 0; i < MAX_INVENTORY_ITEMS; i++ )
	{
		m_iszItems[i] = pPlayer->m_iszInventoryItems[i];
		m_iItemCounts[i] = pPlayer->m_iInventoryCounts[i];
	}
	if( m_iInventoryPolicy == POLICY_STASH )
		pPlayer->RemoveInventory();

	m_iAntidotes = pPlayer->m_rgItems[ITEM_ANTIDOTE];
	m_iRadcans = pPlayer->m_iRadcans;
	m_iAdrenalines = pPlayer->m_iAdrenalines;
	if( m_iSpecialPolicy == POLICY_STASH )
		pPlayer->m_rgItems[ITEM_ANTIDOTE] = pPlayer->m_iRadcans = pPlayer->m_iAdrenalines = 0;

	if( m_iWeaponsPolicy > POLICY_NONE )
		StashWeapons( pPlayer );
}

void CPlayerStash::StashWeapons( CBasePlayer *pPlayer )
{
	for( CBasePlayerItem *&pFirst : pPlayer->m_rgpPlayerItems )
	{
		for( CBasePlayerItem *pItem = pFirst, *pNext; pItem; pItem = pNext )
		{
			pNext = pItem->m_pNext;	// packing changes the list
			PackWeapon( pItem );
		}
	}
	for( int i = 1; i < MAX_AMMO_SLOTS; i++ )
	{
		if( pPlayer->m_rgAmmo[i] > 0 && CBaseWeaponContext::AmmoInfoArray[i].pszName )
			PackAmmo( MAKE_STRING( CBaseWeaponContext::AmmoInfoArray[i].pszName ), pPlayer->m_rgAmmo[i] );
	}
	pPlayer->RemoveAllItems( FALSE );	// ammo and the flags of the weapons
}

void CPlayerStash::Unstash( CBasePlayer *pPlayer )
{
	pPlayer->m_bHidePickups = FBitSet( pev->spawnflags, SF_PLAYERSTASH_HIDE_PICKUPS ) != 0;
	pPlayer->m_bSilentInventory = pPlayer->m_bHidePickups;

	if( m_iHealthPolicy > POLICY_NONE )
	{
		pPlayer->pev->health = m_flHealth;
		pPlayer->pev->max_health = m_flMaxHealth;
	}
	if( m_iArmorPolicy > POLICY_NONE )
	{
		pPlayer->pev->armorvalue = m_flArmor;
		pPlayer->SetMaxArmor( m_flMaxArmor, false );
	}
	if( m_iLightPolicy > POLICY_NONE )
	{
		pPlayer->m_bOwnFlashlight |= m_bFlashlight;
		pPlayer->m_bNightVision |= m_bNightVision;
	}
	if( m_iLongJumpPolicy > POLICY_NONE && m_bLongJump )
		pPlayer->SetLongJump( true );

	if( m_iInventoryPolicy == POLICY_STASH )
	{
		for( int i = 0; i < MAX_INVENTORY_ITEMS; i++ )
			pPlayer->GiveInventoryItem( m_iszItems[i], m_iItemCounts[i], true );
	}
	else if( m_iInventoryPolicy > POLICY_NONE )
	{
		pPlayer->RemoveInventory();	// back to the copy
		for( int i = 0; i < MAX_INVENTORY_ITEMS; i++ )
			pPlayer->GiveInventoryItem( m_iszItems[i], m_iItemCounts[i], true );
	}
	memset( m_iszItems, 0, sizeof( m_iszItems ));
	memset( m_iItemCounts, 0, sizeof( m_iItemCounts ));

	if( m_iSpecialPolicy > POLICY_NONE )
	{
		const bool isCopy = m_iSpecialPolicy != POLICY_STASH;
		int *counts[][2] = { { &pPlayer->m_rgItems[ITEM_ANTIDOTE], &m_iAntidotes }, { &pPlayer->m_iRadcans, &m_iRadcans }, { &pPlayer->m_iAdrenalines, &m_iAdrenalines } };
		for( auto &count : counts )
			*count[0] = *count[1] + ( isCopy ? 0 : *count[0] );
	}
	if( m_iWeaponsPolicy > POLICY_NONE )
		UnstashWeapons( pPlayer );

	pPlayer->m_bHidePickups = false;
}

void CPlayerStash::UnstashWeapons( CBasePlayer *pPlayer )
{
	// first the ammo, so that empty weapons can be used at once
	for( int i = 0; i < MAX_AMMO_SLOTS; i++ )
	{
		if( FStringNull( m_rgiszAmmo[i] ))
			continue;
		pPlayer->GiveAmmo( m_rgAmmo[i], const_cast<char *>( STRING( m_rgiszAmmo[i] )), MaxAmmoCarry( m_rgiszAmmo[i] ));
		m_rgiszAmmo[i] = iStringNull;
		m_rgAmmo[i] = 0;
	}
	for( CBasePlayerItem *&pFirst : m_rgpPlayerItems )
	{
		while( pFirst )
		{
			CBasePlayerItem *pItem = pFirst;
			pFirst = pItem->m_pNext;
			if( pPlayer->AddPlayerItem( pItem ))
				pItem->AttachToPlayer( pPlayer );
			else
				pItem->Kill();	// the player has got the same weapon in the meantime
		}
	}
}
