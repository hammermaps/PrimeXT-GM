/*
trigger_entity_iterator.cpp - activates its target once for each entity with a name or class
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CTriggerEntityIterator : public CPointEntity
{
	DECLARE_CLASS( CTriggerEntityIterator, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	enum { STATUS_ANY = 0, STATUS_ALIVE, STATUS_DEAD };

	string_t	m_name = 0;
	string_t	m_class = 0;
	int	m_status = 0;
	int	m_triggerState = 0;
	string_t	m_afterRun = 0;
	int	m_maxRuns = 0;
};

LINK_ENTITY_TO_CLASS( trigger_entity_iterator, CTriggerEntityIterator );

BEGIN_DATADESC( CTriggerEntityIterator )
	DEFINE_KEYFIELD( m_name, FIELD_STRING, "name_filter" ),
	DEFINE_KEYFIELD( m_class, FIELD_STRING, "classname_filter" ),
	DEFINE_KEYFIELD( m_status, FIELD_INTEGER, "status_filter" ),
	DEFINE_KEYFIELD( m_triggerState, FIELD_INTEGER, "triggerstate" ),
	DEFINE_KEYFIELD( m_afterRun, FIELD_STRING, "trigger_after_run" ),
	DEFINE_KEYFIELD( m_maxRuns, FIELD_INTEGER, "maximum_runs" ),
END_DATADESC()

void CTriggerEntityIterator::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "name_filter" ))
		m_name = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "classname_filter" ))
		m_class = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "status_filter" ))
		m_status = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "triggerstate" ))
		m_triggerState = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trigger_after_run" ))
		m_afterRun = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "maximum_runs" ))
		m_maxRuns = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerEntityIterator::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const USE_TYPE type = m_triggerState == 0 ? USE_OFF : m_triggerState == 1 ? USE_ON : USE_TOGGLE;

	for( EHANDLE &entity : UTIL_FindEntities( STRING( m_name ), STRING( m_class ), pActivator ))
	{
		// the target of another entity may have removed it
		if( entity == NULL || ( m_status == STATUS_ALIVE && entity->pev->deadflag != DEAD_NO ) || ( m_status == STATUS_DEAD && entity->pev->deadflag == DEAD_NO ))
			continue;
		UTIL_FireTargets( pev->target, entity, this, type );
	}

	UTIL_FireTargets( m_afterRun, pActivator, this, USE_TOGGLE );
	if( m_maxRuns > 0 && --m_maxRuns == 0 )
		UTIL_Remove( this );
}
