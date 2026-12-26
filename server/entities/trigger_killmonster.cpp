/*
trigger_killmonster.cpp - kills monsters by name, class or squad
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "basemonster.h"

#define SF_KILLMONSTER_ONCE	BIT( 0 )
#define SF_KILLMONSTER_GIB	BIT( 4 )

class CTriggerKillMonster : public CPointEntity
{
	DECLARE_CLASS( CTriggerKillMonster, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
};

LINK_ENTITY_TO_CLASS( trigger_killmonster, CTriggerKillMonster );

void CTriggerKillMonster::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const bool squadOnly = FStringNull( pev->target ) && FStringNull( pev->message );
	std::vector<EHANDLE> list = UTIL_FindEntities( GetTarget(), GetMessage(), pActivator );

	if( squadOnly && !FStringNull( pev->netname ))
	{
		for( CBaseEntity *entity = NULL; ( entity = UTIL_FindEntityByString( entity, "netname", GetNetname( ))) != NULL; )
			list.push_back( EHANDLE( entity ));
	}

	for( EHANDLE &entity : list )
	{
		CBaseMonster *monster = entity != NULL ? entity->MyMonsterPointer() : NULL;
		if( !monster || ( !FStringNull( pev->netname ) && !FStrEq( monster->GetNetname(), GetNetname( ))))
			continue;

		monster->m_LastHitGroup = RANDOM_LONG( HITGROUP_GENERIC, HITGROUP_STOMACH );	// different death animations
		UTIL_KillEntity( monster, pev, pev, FBitSet( pev->spawnflags, SF_KILLMONSTER_GIB ));
	}

	if( FBitSet( pev->spawnflags, SF_KILLMONSTER_ONCE ))
		UTIL_Remove( this );
}
