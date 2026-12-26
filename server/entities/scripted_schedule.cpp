/*
scripted_schedule.cpp - tells a monster to move away, to hide, to look at or to go to a place
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "key_reader.h"
#include "schedule.h"

enum
{
	SCHEDULE_CLEAR = 0,
	SCHEDULE_MOVE_AWAY,
	SCHEDULE_RETREAT,
	SCHEDULE_INVESTIGATE,
	SCHEDULE_TURN,
	SCHEDULE_MOVE_TO,
	SCHEDULE_COUNT,
};

class CScriptedSchedule : public CPointEntity
{
	DECLARE_CLASS( CScriptedSchedule, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	string_t	m_iszEntity = iStringNull;
	string_t	m_iszSpot = iStringNull;
	int	m_schedule = SCHEDULE_CLEAR;
	int	m_movePreference = 0;	// 1 walk, 2 run
	int	m_spotPreference = 0;	// 1 position, 2 entity
	float	m_minDist = 0.0f;
	float	m_maxDist = 0.0f;
};

LINK_ENTITY_TO_CLASS( scripted_schedule, CScriptedSchedule );

BEGIN_DATADESC( CScriptedSchedule )
	DEFINE_KEYFIELD( m_iszEntity, FIELD_STRING, "entity" ),
	DEFINE_KEYFIELD( m_iszSpot, FIELD_STRING, "spot_entity" ),
	DEFINE_KEYFIELD( m_schedule, FIELD_INTEGER, "schedule" ),
	DEFINE_KEYFIELD( m_movePreference, FIELD_INTEGER, "move_preference" ),
	DEFINE_KEYFIELD( m_spotPreference, FIELD_INTEGER, "spot_preference" ),
	DEFINE_KEYFIELD( m_minDist, FIELD_FLOAT, "mindist" ),
	DEFINE_KEYFIELD( m_maxDist, FIELD_FLOAT, "maxdist" ),
END_DATADESC()

void CScriptedSchedule::KeyValue( KeyValueData *pkvd )
{
	if ( !ReadStringKey( pkvd, "entity", m_iszEntity ) && !ReadStringKey( pkvd, "spot_entity", m_iszSpot )
		&& !ReadKey( pkvd, "schedule", m_schedule ) && !ReadKey( pkvd, "move_preference", m_movePreference )
		&& !ReadKey( pkvd, "spot_preference", m_spotPreference ) && !ReadKey( pkvd, "mindist", m_minDist )
		&& !ReadKey( pkvd, "maxdist", m_maxDist ))
		BaseClass::KeyValue( pkvd );
}

void CScriptedSchedule::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	static const int schedules[SCHEDULE_COUNT] = { SCHED_NONE, SCHED_MOVE_AWAY_FROM_SPOT, SCHED_RETREAT_FROM_SPOT, SCHED_INVESTIGATE_SPOT,
		SCHED_FACE_SPOT, SCHED_MOVE_TO_SPOT };

	if ( m_schedule < 0 || m_schedule >= SCHEDULE_COUNT )
	{
		ALERT( at_error, "%s \"%s\": unknown schedule %d\n", GetClassname(), GetTargetname(), m_schedule );
		return;
	}

	// without a spot a monster runs away from where it stands, or it goes here
	CBaseEntity *pSpot = NULL;
	if ( !FStringNull( m_iszSpot ))
	{
		pSpot = UTIL_FindEntityByTargetname( NULL, STRING( m_iszSpot ), pActivator );
		if ( !pSpot )
		{
			ALERT( at_warning, "%s \"%s\": can't find the spot \"%s\"\n", GetClassname(), GetTargetname(), STRING( m_iszSpot ));
			return;
		}
	}
	else if ( m_schedule >= SCHEDULE_INVESTIGATE )
		pSpot = this;

	CBaseMonster::spot_params_t params;
	params.minDist = m_minDist;
	params.maxDist = m_maxDist;
	params.activity = m_movePreference == 1 ? ACT_WALK : m_movePreference == 2 ? ACT_RUN : 0;
	params.positionOnly = m_spotPreference == 1;

	bool found = false;
	CBaseEntity *pEntity = NULL;
	while (( pEntity = UTIL_FindEntityByTargetname( pEntity, STRING( m_iszEntity ), pActivator )) != NULL )
	{
		CBaseMonster *pMonster = pEntity->MyMonsterPointer();
		if ( !pMonster || pEntity->IsPlayer( ))
			continue;
		found = true;
		if ( m_schedule == SCHEDULE_CLEAR )
			pMonster->ClearSuggestedSchedule();
		else
			pMonster->SuggestSchedule( schedules[m_schedule], pSpot, params );
	}
	if ( !found )
		ALERT( at_aiconsole, "%s \"%s\": no monster \"%s\"\n", GetClassname(), GetTargetname(), STRING( m_iszEntity ));
}
