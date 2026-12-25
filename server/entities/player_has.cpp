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

BEGIN_DATADESC( CPlayerHasThing )
	DEFINE_KEYFIELD( m_iszPassTarget, FIELD_STRING, "pass_target" ),
	DEFINE_KEYFIELD( m_iszFailTarget, FIELD_STRING, "fail_target" ),
END_DATADESC()

void CPlayerHasThing::KeyValue( KeyValueData *pkvd )
{
	if( !ReadStringKey( pkvd, "pass_target", m_iszPassTarget ) && !ReadStringKey( pkvd, "fail_target", m_iszFailTarget ))
		BaseClass::KeyValue( pkvd );
}

void CPlayerHasThing::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator, false );
	if( !pPlayer )
		return;
	const string_t target = HasThing( pPlayer ) ? m_iszPassTarget : m_iszFailTarget;
	if( !FStringNull( target ))
		UTIL_FireTargets( STRING( target ), pActivator, this, USE_TOGGLE, 0 );
}

STATE CPlayerHasThing::GetState( CBaseEntity *pActivator )
{
	CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator, false );
	return pPlayer && HasThing( pPlayer ) ? STATE_ON : STATE_OFF;
}

class CPlayerHasItem : public CPlayerHasThing
{
	DECLARE_CLASS( CPlayerHasItem, CPlayerHasThing );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadKey( pkvd, "item_type", pev->impulse ))
			BaseClass::KeyValue( pkvd );
	}

private:
	enum { SUIT = 0, FLASHLIGHT, NIGHT_VISION, ANY_LIGHT, LONG_JUMP };

	bool HasThing( CBasePlayer *pPlayer )
	{
		switch( pev->impulse )
		{
		case SUIT: return pPlayer->HasWeapon( WEAPON_SUIT );
		case FLASHLIGHT: return pPlayer->HasFlashlight();
		case NIGHT_VISION: return pPlayer->m_bNightVision;
		case ANY_LIGHT: return pPlayer->HasFlashlight() || pPlayer->m_bNightVision;
		case LONG_JUMP: return pPlayer->m_fLongJump;
		}
		return false;
	}
};

LINK_ENTITY_TO_CLASS( player_hasitem, CPlayerHasItem );

class CPlayerHasWeapon : public CPlayerHasThing
{
	DECLARE_CLASS( CPlayerHasWeapon, CPlayerHasThing );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadStringKey( pkvd, "weapon_name", pev->message ))
			BaseClass::KeyValue( pkvd );
	}

private:
	bool HasThing( CBasePlayer *pPlayer )
	{
		return FStringNull( pev->message ) ? pPlayer->HasWeapons() : pPlayer->HasNamedPlayerItem( STRING( pev->message ));
	}
};

LINK_ENTITY_TO_CLASS( player_hasweapon, CPlayerHasWeapon );

class CPlayerHasInventory : public CPlayerHasThing
{
	DECLARE_CLASS( CPlayerHasInventory, CPlayerHasThing );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadStringKey( pkvd, "item_name", pev->message ))
			BaseClass::KeyValue( pkvd );
	}

private:
	bool HasThing( CBasePlayer *pPlayer )
	{
		return !FStringNull( pev->message ) && pPlayer->InventoryIndex( STRING( pev->message )) >= 0;
	}
};

LINK_ENTITY_TO_CLASS( player_hasinventory, CPlayerHasInventory );
