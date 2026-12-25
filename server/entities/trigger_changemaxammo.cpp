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
#include "key_reader.h"
#include "weapons.h"
#include "gamerules.h"

enum
{
	LIMIT_SET = 0,
	LIMIT_RESET,
	LIMIT_ADD,
	LIMIT_SUBTRACT,
};

#define SF_MAXAMMO_ALL_PLAYERS	BIT( 0 )
#define SF_MAXAMMO_REMOVE_EXCESS	BIT( 1 )

#define MAX_AMMO_LIMIT		254	// AmmoX sends one byte
#define MAX_CLIP_LIMIT		127	// CurWeapon sends one signed byte

// changes how much of an ammo the player can carry
class CTriggerChangeMaxAmmo : public CPointEntity
{
	DECLARE_CLASS( CTriggerChangeMaxAmmo, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadKey( pkvd, "m_iMaxAmmo", pev->impulse ) && !ReadKey( pkvd, "m_Mode", pev->button ))
			BaseClass::KeyValue( pkvd );
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

private:
	void Change( CBasePlayer *pPlayer, int index );
};

LINK_ENTITY_TO_CLASS( trigger_changemaxammo, CTriggerChangeMaxAmmo );

void CTriggerChangeMaxAmmo::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const int index = FStringNull( pev->message ) ? -1 : CBasePlayer::GetAmmoIndex( STRING( pev->message ));
	if( index < 0 || pev->impulse < 0 )
	{
		ALERT( at_warning, "%s \"%s\": wrong ammo \"%s\" or amount %d\n", GetClassname(), GetTargetname(), STRING( pev->message ), pev->impulse );
		return;
	}

	if( FBitSet( pev->spawnflags, SF_MAXAMMO_ALL_PLAYERS ))
	{
		for( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			if( CBaseEntity *pPlayer = UTIL_PlayerByIndex( i ))
				Change( (CBasePlayer *)pPlayer, index );
		}
	}
	else if( CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator, false ))
		Change( pPlayer, index );

	SUB_UseTargets( this, USE_TOGGLE, 0 );
}

void CTriggerChangeMaxAmmo::Change( CBasePlayer *pPlayer, int index )
{
	int limit = pev->impulse;
	if( pev->button == LIMIT_ADD )
		limit = pPlayer->GetMaxAmmo( index ) + pev->impulse;
	else if( pev->button == LIMIT_SUBTRACT )
		limit = pPlayer->GetMaxAmmo( index ) - pev->impulse;

	if( pev->button == LIMIT_RESET )
		pPlayer->m_iMaxAmmo[index] = 0;
	else
		pPlayer->m_iMaxAmmo[index] = limit > 0 ? Q_min( limit, MAX_AMMO_LIMIT ) : -1;
	pPlayer->m_bSendWeaponLimits = true;

	limit = pPlayer->GetMaxAmmo( index );
	if( !FBitSet( pev->spawnflags, SF_MAXAMMO_REMOVE_EXCESS ) || pPlayer->m_rgAmmo[index] <= limit )
		return;
	pPlayer->m_rgAmmo[index] = limit;
	if( limit > 0 )
		return;

	// grenades and the like are gone with their last piece
	for( CBasePlayerItem *pFirst : pPlayer->m_rgpPlayerItems )
	{
		for( CBasePlayerItem *pItem = pFirst, *pNext; pItem; pItem = pNext )
		{
			pNext = pItem->m_pNext;
			CBasePlayerWeapon *pWeapon = (CBasePlayerWeapon *)pItem->GetWeaponPtr();
			if( pWeapon && FBitSet( pItem->iFlags(), ITEM_FLAG_EXHAUSTIBLE ) && pItem->pszAmmo1()
				&& CBasePlayer::GetAmmoIndex( pItem->pszAmmo1( )) == index )
				pWeapon->RetireWeapon();
		}
	}
}

enum
{
	EXCESS_REMOVE = 0,
	EXCESS_TO_AMMO,
	EXCESS_KEEP,
};

// changes the size of the clip of a weapon that the player has
class CTriggerChangeMaxClip : public CPointEntity
{
	DECLARE_CLASS( CTriggerChangeMaxClip, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadKey( pkvd, "m_iMaxClip", pev->impulse ) && !ReadKey( pkvd, "m_Mode", pev->button )
			&& !ReadKey( pkvd, "m_ExcessMode", pev->team ))
			BaseClass::KeyValue( pkvd );
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
};

LINK_ENTITY_TO_CLASS( trigger_changemaxclip, CTriggerChangeMaxClip );

void CTriggerChangeMaxClip::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( FStringNull( pev->message ) || ( pev->impulse <= 0 && pev->button != LIMIT_RESET ))
	{
		ALERT( at_warning, "%s \"%s\": wrong weapon \"%s\" or size %d\n", GetClassname(), GetTargetname(), STRING( pev->message ), pev->impulse );
		return;
	}

	CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator, false );
	CBasePlayerItem *pItem = pPlayer ? pPlayer->GetNamedPlayerItem( STRING( pev->message )) : NULL;
	CBasePlayerWeapon *pWeapon = pItem ? (CBasePlayerWeapon *)pItem->GetWeaponPtr() : NULL;
	if( !pWeapon )
		return;
	if( pWeapon->iMaxClip() <= 0 )
	{
		ALERT( at_warning, "%s \"%s\": %s has no clip\n", GetClassname(), GetTargetname(), STRING( pev->message ));
		return;
	}

	int size = pev->impulse;
	if( pev->button == LIMIT_ADD )
		size = pWeapon->iMaxClip() + pev->impulse;
	else if( pev->button == LIMIT_SUBTRACT )
		size = pWeapon->iMaxClip() - pev->impulse;
	pWeapon->SetMaxClip( pev->button == LIMIT_RESET ? 0 : bound( 1, size, MAX_CLIP_LIMIT ));

	int &clip = pWeapon->m_pWeaponContext->m_iClip;
	const int excess = clip - pWeapon->iMaxClip();
	if( excess <= 0 || pev->team == EXCESS_KEEP )
		return;
	clip -= excess;
	if( pev->team == EXCESS_TO_AMMO )
		pPlayer->GiveAmmo( excess, const_cast<char *>( pWeapon->pszAmmo1( )), pWeapon->iMaxAmmo1( ));
}
