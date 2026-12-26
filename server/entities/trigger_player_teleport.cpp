/*
trigger_player_teleport.cpp - moves the player who activated it
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"

#define SF_TELEPORT_RANDOM		BIT( 6 )
#define SF_TELEPORT_KEEP_ANGLES	BIT( 8 )
#define SF_TELEPORT_KEEP_VELOCITY	BIT( 9 )

class CTriggerPlayerTeleport : public CPointEntity
{
	DECLARE_CLASS( CTriggerPlayerTeleport, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
};

LINK_ENTITY_TO_CLASS( trigger_player_teleport, CTriggerPlayerTeleport );

void CTriggerPlayerTeleport::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !pActivator || !pActivator->IsPlayer( ))
		return;

	CBaseEntity *destination = this;
	if( !FStringNull( pev->target ))
	{
		std::vector<EHANDLE> list = UTIL_FindEntities( GetTarget(), NULL, pActivator );
		if( list.empty( ))
		{
			ALERT( at_error, "trigger_player_teleport \"%s\": no entity \"%s\"\n", GetTargetname(), GetTarget( ));
			return;
		}
		destination = list[FBitSet( pev->spawnflags, SF_TELEPORT_RANDOM ) ? RANDOM_LONG( 0, list.size() - 1 ) : 0];
	}

	Vector origin = destination->GetAbsOrigin(), angles = destination->GetAbsAngles();
	origin.z += 1.0f - pActivator->pev->mins.z;	// the destination is at the feet

	((CBasePlayer *)pActivator)->LetGoRope();
	pActivator->Teleport( &origin, FBitSet( pev->spawnflags, SF_TELEPORT_KEEP_ANGLES ) ? NULL : &angles, FBitSet( pev->spawnflags, SF_TELEPORT_KEEP_VELOCITY ) ? NULL : &g_vecZero );
	ClearBits( pActivator->pev->flags, FL_ONGROUND );
}
