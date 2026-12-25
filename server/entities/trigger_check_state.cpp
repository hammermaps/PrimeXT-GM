/*
trigger_check_state.cpp - asks an entity whether it is on
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CTriggerCheckState : public CPointEntity
{
	DECLARE_CLASS( CTriggerCheckState, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	string_t	m_entity = 0;
	string_t	m_onOff = 0;
	string_t	m_onOn = 0;
	string_t	m_onAbsent = 0;
};

LINK_ENTITY_TO_CLASS( trigger_check_state, CTriggerCheckState );

BEGIN_DATADESC( CTriggerCheckState )
	DEFINE_KEYFIELD( m_entity, FIELD_STRING, "entity" ),
	DEFINE_KEYFIELD( m_onOff, FIELD_STRING, "fire_if_off" ),
	DEFINE_KEYFIELD( m_onOn, FIELD_STRING, "fire_if_on" ),
	DEFINE_KEYFIELD( m_onAbsent, FIELD_STRING, "fire_if_absent" ),
END_DATADESC()

void CTriggerCheckState::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "entity" ))
		m_entity = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fire_if_off" ))
		m_onOff = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fire_if_on" ))
		m_onOn = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fire_if_absent" ))
		m_onAbsent = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerCheckState::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( FStringNull( m_entity ))
		return;

	CBaseEntity *entity = UTIL_FindEntityByTargetname( NULL, STRING( m_entity ), pActivator );
	if( !entity )
	{
		UTIL_FireTargets( m_onAbsent, pActivator, this, USE_TOGGLE );
		return;
	}

	const bool on = entity->GetState( pActivator ) == STATE_ON;
	UTIL_FireTargets( pev->target, pActivator, this, on ? USE_ON : USE_OFF );
	UTIL_FireTargets( on ? m_onOn : m_onOff, pActivator, this, USE_TOGGLE );
}
