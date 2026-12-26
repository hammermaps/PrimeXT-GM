/*
env_stompshooter.cpp - sends a stomp of the gargantua on each trigger
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "gargantua_stomp.h"
#include "skill_values.h"

#define SF_STOMPSHOOTER_ONCE	BIT( 0 )

class CStompShooter : public CPointEntity
{
	DECLARE_CLASS( CStompShooter, CPointEntity );
public:
	void Spawn( void ) override { Precache(); }

	void Precache( void ) override
	{
		UTIL_PrecacheOther( "garg_stomp" );
		PrecacheSoundScript({ "Garg.StompBuzz", CHAN_BODY, { "weapons/mine_charge.wav" }});
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		const Vector start = GetAbsOrigin();
		Vector end;

		if( FStringNull( pev->target ))
		{
			UTIL_MakeVectors( GetAbsAngles( ));
			TraceResult tr;
			UTIL_TraceLine( start, start + gpGlobals->v_forward * 1024.0f, ignore_monsters, edict(), &tr );
			end = tr.vecEndPos;
			end.z = start.z;
		}
		else
		{
			CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, GetTarget(), pActivator );
			if( !target )
			{
				ALERT( at_error, "env_stompshooter \"%s\": no entity \"%s\"\n", GetTargetname(), GetTarget( ));
				return;
			}
			end = target->GetAbsOrigin();
		}

		CBaseEntity *owner = FStringNull( pev->netname ) ? NULL : UTIL_FindEntityByTargetname( NULL, STRING( pev->netname ), pActivator );
		CStomp::StompCreate( start, end, pev->speed, SkillValue( "gargantua_dmg_stomp" ), owner );

		if( FBitSet( pev->spawnflags, SF_STOMPSHOOTER_ONCE ))
			UTIL_Remove( this );
	}
};
LINK_ENTITY_TO_CLASS( env_stompshooter, CStompShooter );
