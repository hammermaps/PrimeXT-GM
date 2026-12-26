/*
trigger_look.cpp - activates its target when a player inside looks at an entity
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "triggers.h"

#define SF_LOOK_ONCE	BIT( 0 )

class CTriggerLook : public CBaseTrigger
{
	DECLARE_CLASS( CTriggerLook, CBaseTrigger );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Spawn( void ) override;
	void LookTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();

private:
	EHANDLE	m_hLooker;
	float	m_lookStart = 0.0f;
	float	m_lastTouch = 0.0f;

	float	m_fieldOfView = 0.0f;
	float	m_lookTime = 0.0f;
};

LINK_ENTITY_TO_CLASS( trigger_look, CTriggerLook );

BEGIN_DATADESC( CTriggerLook )
	DEFINE_KEYFIELD( m_fieldOfView, FIELD_FLOAT, "field_of_view" ),
	DEFINE_KEYFIELD( m_lookTime, FIELD_FLOAT, "look_time" ),
	DEFINE_FIELD( m_hLooker, FIELD_EHANDLE ),
	DEFINE_FIELD( m_lookStart, FIELD_TIME ),
	DEFINE_FIELD( m_lastTouch, FIELD_TIME ),
	DEFINE_FUNCTION( LookTouch ),
END_DATADESC()

void CTriggerLook::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "field_of_view" ))
		m_fieldOfView = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "look_time" ))
		m_lookTime = Q_atof( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerLook::Spawn( void )
{
	InitTrigger();
	SetTouch( &CTriggerLook::LookTouch );
}

void CTriggerLook::LookTouch( CBaseEntity *pOther )
{
	if( !pOther->IsPlayer() || !pOther->IsAlive() || FStringNull( pev->netname ) || IsLockedByMaster( pOther ))
		return;

	// only the first of several players counts until this player leaves or looks away
	const bool looked = m_hLooker != NULL && gpGlobals->time - m_lastTouch < 0.2f;
	if( looked && m_hLooker != pOther )
		return;

	CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, GetNetname(), pOther );
	if( !target )
		return;

	const Vector position = target->IsBSPModel() ? target->Center() : target->GetAbsOrigin();
	UTIL_MakeVectors( pOther->pev->v_angle );
	if( DotProduct( gpGlobals->v_forward, ( position - pOther->EyePosition( )).Normalize( )) <= m_fieldOfView )
	{
		if( m_hLooker == pOther )
			m_hLooker = NULL;
		return;
	}

	if( !looked )
	{
		m_hLooker = pOther;
		m_lookStart = gpGlobals->time;
	}
	m_lastTouch = gpGlobals->time;

	if( gpGlobals->time - m_lookStart < m_lookTime )
		return;

	m_hLooker = NULL;
	if( FBitSet( pev->spawnflags, SF_LOOK_ONCE ))
	{
		SetTouch( NULL );
		SetThink( &CBaseEntity::SUB_Remove );
		SetNextThink( 0 );
	}
	SUB_UseTargets( pOther, USE_TOGGLE, 0 );
}
