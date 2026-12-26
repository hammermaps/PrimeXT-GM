/*
trigger_respawn.cpp - brings all players back to the start
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "client.h"
#include "gamerules.h"

#define SF_RESPAWN_KEEP_LIVING	BIT( 2 )

class CTriggerRespawn : public CPointEntity
{
	DECLARE_CLASS( CTriggerRespawn, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
};

LINK_ENTITY_TO_CLASS( trigger_respawn, CTriggerRespawn );

void CTriggerRespawn::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if( !player || !player->IsPlayer( ))
			continue;

		if( !player->IsAlive( ))
			respawn( player, !FBitSet( player->m_afPhysicsFlags, PFLAG_OBSERVER ));
		else if( !FBitSet( pev->spawnflags, SF_RESPAWN_KEEP_LIVING ))
		{
			player->LetGoRope();
			g_pGameRules->GetPlayerSpawnSpot( player );
			player->pev->health = Q_max( player->pev->max_health, player->pev->health );
		}
	}
}
