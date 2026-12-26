/*
trigger_usetool.cpp - zones in which a tool works
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "locus.h"
#include "trigger_usetool.h"

#define SF_USETOOL_ONCE		BIT( 0 )

class CTriggerUseTool : public CBaseDelay
{
	DECLARE_CLASS( CTriggerUseTool, CBaseDelay );
public:
	void Spawn( void ) override
	{
		if( FStringNull( pev->netname ))
			ALERT( at_warning, "trigger_usetool without a tool name\n" );
		pev->solid = SOLID_NOT;
		pev->movetype = MOVETYPE_NONE;
		SET_MODEL( edict(), STRING( pev->model ));
		SetBits( pev->effects, EF_NODRAW );
	}

	void KeyValue( KeyValueData *pkvd ) override
	{
		pkvd->fHandled = TRUE;
		if( FStrEq( pkvd->szKeyName, "toolname" ))
			pev->netname = ALLOC_STRING( pkvd->szValue );
		else if( FStrEq( pkvd->szKeyName, "tooltarget" ))
			pev->message = ALLOC_STRING( pkvd->szValue );
		else if( FStrEq( pkvd->szKeyName, "master" ))
			m_master = ALLOC_STRING( pkvd->szValue );
		else
		{
			pkvd->fHandled = FALSE;
			BaseClass::KeyValue( pkvd );
		}
	}

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		if( !pActivator || !pActivator->IsPlayer( ))
			return;

		SUB_UseTargets( pActivator, USE_TOGGLE, 0.0f );
		if( FBitSet( pev->spawnflags, SF_USETOOL_ONCE ))
			UTIL_Remove( this );
	}

	bool Holds( CBasePlayer *player, const char *tool )
	{
		if( FStringNull( pev->netname ) || !FStrEq( STRING( pev->netname ), tool ))
			return false;

		for( int i = 0; i < 3; i++ )
		{
			if( player->pev->absmin[i] > pev->absmax[i] || player->pev->absmax[i] < pev->absmin[i] )
				return false;
		}

		if( !FStringNull( m_master ) && !UTIL_IsMasterTriggered( m_master, player ))
			return false;

		Vector target;
		if( !FStringNull( pev->message ) && TryCalcLocus_Position( this, player, STRING( pev->message ), target ))
		{
			UTIL_MakeVectors( player->pev->v_angle );
			if( DotProduct(( target - player->GetGunPosition( )).Normalize(), gpGlobals->v_forward ) < 0.9f )
				return false;
		}
		return true;
	}

	DECLARE_DATADESC();

private:
	string_t	m_master = 0;
};

LINK_ENTITY_TO_CLASS( trigger_usetool, CTriggerUseTool );

BEGIN_DATADESC( CTriggerUseTool )
	DEFINE_FIELD( m_master, FIELD_STRING ),
END_DATADESC()

CBaseEntity *FindUseToolZone( CBasePlayer *player, const char *tool )
{
	CBaseEntity *entity = NULL;

	while(( entity = UTIL_FindEntityByClassname( entity, "trigger_usetool" )) != NULL )
	{
		if( static_cast<CTriggerUseTool *>( entity )->Holds( player, tool ))
			return entity;
	}
	return NULL;
}
