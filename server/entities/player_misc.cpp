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

class CPlayerDeployWeapon : public CPointEntity
{
	DECLARE_CLASS( CPlayerDeployWeapon, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadStringKey( pkvd, "weapon_name", pev->netname ))
			BaseClass::KeyValue( pkvd );
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator );
		if( pPlayer && !FStringNull( pev->netname ))
			pPlayer->SelectItem( STRING( pev->netname ));
	}
};

LINK_ENTITY_TO_CLASS( player_deployweapon, CPlayerDeployWeapon );

class CPlayerSpeed : public CPointEntity
{
	DECLARE_CLASS( CPlayerSpeed, CPointEntity );
public:
	bool PreKeyValue( const char *key, const char *value )
	{
		if( !FStrEq( key, "maxspeed" ))	// a variable of the engine that is not saved
			return false;
		pev->health = Q_atof( value );
		return true;
	}

	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadKey( pkvd, "value_notion", pev->impulse ))
			BaseClass::KeyValue( pkvd );
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator, false );
		if( !pPlayer )
			return;
		pPlayer->m_flSpeedOverride = Q_max( pev->health, 0.0f );
		pPlayer->m_bSpeedAbsolute = pev->impulse != 0;
		if( pPlayer->m_flSpeedOverride <= 0.0f )
			pPlayer->pev->maxspeed = 0.0f;	// usual speed
	}
};

LINK_ENTITY_TO_CLASS( player_speed, CPlayerSpeed );

#define SF_HEVSENTENCE_QUEUE	BIT( 1 )

class CPlayerHevSentence : public CPointEntity
{
	DECLARE_CLASS( CPlayerHevSentence, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadKey( pkvd, "norepeat", pev->impulse ))
			BaseClass::KeyValue( pkvd );
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator, false );
		if( !pPlayer )
			return;

		if( FStringNull( pev->message ))
		{
			pPlayer->SetSuitUpdate( NULL, FALSE, 0 );	// clears the queue
			return;
		}

		const char *name = STRING( pev->message );
		const bool isGroup = *name != '!';
		if( FBitSet( pev->spawnflags, SF_HEVSENTENCE_QUEUE ))
			pPlayer->SetSuitUpdate( const_cast<char *>( name ), isGroup, pev->impulse );
		else if( isGroup )
			EMIT_GROUPNAME_SUIT( pPlayer->edict(), name );
		else
			EMIT_SOUND_SUIT( pPlayer->edict(), name );
	}
};

LINK_ENTITY_TO_CLASS( player_hevsentence, CPlayerHevSentence );

class CPlayerFlicker : public CPointEntity
{
	DECLARE_CLASS( CPlayerFlicker, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator, false );
		if( !pPlayer || !ShouldToggle( useType, pPlayer->m_bFlashlightFlicker ))
			return;
		pPlayer->m_bFlashlightFlicker = !pPlayer->m_bFlashlightFlicker;
		pPlayer->m_flNextFlicker = gpGlobals->time + 0.2f;
		if( !pPlayer->m_bFlashlightFlicker && pPlayer->FlashlightIsOn( ))
			SetBits( pPlayer->pev->effects, EF_DIMLIGHT );
	}
};

LINK_ENTITY_TO_CLASS( player_flicker, CPlayerFlicker );
