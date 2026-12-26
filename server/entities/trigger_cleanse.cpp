/*
trigger_cleanse.cpp - ends poison, radiation and other lasting damage of a player
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"

class CTriggerCleanse : public CPointEntity
{
	DECLARE_CLASS( CTriggerCleanse, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	int	m_damageType = 0;
};

LINK_ENTITY_TO_CLASS( trigger_cleanse, CTriggerCleanse );

BEGIN_DATADESC( CTriggerCleanse )
	DEFINE_KEYFIELD( m_damageType, FIELD_INTEGER, "timeddmgtype" ),
END_DATADESC()

void CTriggerCleanse::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "timeddmgtype" ))
		m_damageType = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerCleanse::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !pActivator || !pActivator->IsPlayer( ))
	{
		ALERT( at_warning, "trigger_cleanse \"%s\": the activator is not a player\n", GetTargetname( ));
		return;
	}

	CBasePlayer *player = (CBasePlayer *)pActivator;
	const int types = m_damageType == -1 ? ( DMG_TIMEBASED & ~DMG_DROWNRECOVER ) : ( m_damageType & DMG_TIMEBASED );

	for( int i = 0; i < CDMG_TIMEBASED; i++ )
	{
		if( FBitSet( types, DMG_PARALYZE << i ))
			player->m_rgbTimeBasedDamage[i] = 0;
	}
	ClearBits( player->m_bitsDamageType, types );
}
