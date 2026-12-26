/*
trigger_sensor.cpp - activates its target for entities nearby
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
#include "locus.h"

class CTriggerSensor : public CPointEntity
{
	DECLARE_CLASS( CTriggerSensor, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	enum { POLICY_ALL = 0, POLICY_CLOSEST, POLICY_FARTHEST };
	enum
	{
		RELATIONSHIP_ANY = 0, RELATIONSHIP_NEUTRAL, RELATIONSHIP_ENEMY, RELATIONSHIP_ENEMY_OR_NEUTRAL,
		RELATIONSHIP_ALLY, RELATIONSHIP_ALLY_OR_NEUTRAL,
	};

	bool Accepts( CBaseEntity *entity ) const;
	Vector GetTracePoint( CBaseEntity *entity, const Vector &from ) const;

	float	m_radius = 192.0f;
	string_t	m_position = 0;
	int	m_lineBlocked = 0;
	int	m_traceTo = 0;
	int	m_policy = 0;
	int	m_alive = 0;
	int	m_takeDamage = 0;
	string_t	m_sensedMaster = 0;
	string_t	m_sensedClassname = 0;
	int	m_class = 0;
	int	m_relationship = 0;
};

LINK_ENTITY_TO_CLASS( trigger_sensor, CTriggerSensor );

BEGIN_DATADESC( CTriggerSensor )
	DEFINE_KEYFIELD( m_radius, FIELD_FLOAT, "radius" ),
	DEFINE_KEYFIELD( m_position, FIELD_STRING, "position" ),
	DEFINE_KEYFIELD( m_lineBlocked, FIELD_INTEGER, "line_blocked" ),
	DEFINE_KEYFIELD( m_traceTo, FIELD_INTEGER, "trace_to" ),
	DEFINE_KEYFIELD( m_policy, FIELD_INTEGER, "fire_trigger_policy" ),
	DEFINE_KEYFIELD( m_alive, FIELD_INTEGER, "alive_filter" ),
	DEFINE_KEYFIELD( m_takeDamage, FIELD_INTEGER, "takedamage_filter" ),
	DEFINE_KEYFIELD( m_sensedMaster, FIELD_STRING, "sensed_master" ),
	DEFINE_KEYFIELD( m_sensedClassname, FIELD_STRING, "sensed_classname" ),
	DEFINE_KEYFIELD( m_class, FIELD_INTEGER, "classify" ),
	DEFINE_KEYFIELD( m_relationship, FIELD_INTEGER, "relationship_filter" ),
END_DATADESC()

void CTriggerSensor::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "radius" ))
		m_radius = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "position" ))
		m_position = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "line_blocked" ))
		m_lineBlocked = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trace_to" ))
		m_traceTo = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "fire_trigger_policy" ))
		m_policy = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "alive_filter" ))
		m_alive = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "takedamage_filter" ))
		m_takeDamage = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "sensed_master" ))
		m_sensedMaster = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "sensed_classname" ))
		m_sensedClassname = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "classify" ))
		m_class = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "relationship_filter" ))
		m_relationship = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

bool CTriggerSensor::Accepts( CBaseEntity *entity ) const
{
	if( !FStringNull( m_sensedClassname ) && !FClassnameIs( entity->pev, STRING( m_sensedClassname )))
		return false;

	switch( m_takeDamage )
	{
	case -1: if( entity->pev->takedamage != DAMAGE_NO ) return false; break;
	case 1: if( entity->pev->takedamage == DAMAGE_NO ) return false; break;
	case 2: if( entity->pev->takedamage != DAMAGE_AIM ) return false; break;
	}

	switch( m_alive )
	{
	case -1: if( entity->pev->deadflag == DEAD_NO ) return false; break;
	case 1: if( entity->pev->deadflag != DEAD_NO || entity->pev->health <= 0.0f ) return false; break;
	}

	if( m_relationship != RELATIONSHIP_ANY )
	{
		const int other = entity->Classify();
		const int to = CBaseMonster::DefaultRelationship( m_class, other );
		const int from = CBaseMonster::DefaultRelationship( other, m_class );
		// fear counts as neutral
		const bool enemy = to >= R_DL || from >= R_DL;
		const bool ally = !enemy && ( to == R_AL || from == R_AL );
		const bool neutral = !enemy && !ally;

		switch( m_relationship )
		{
		case RELATIONSHIP_NEUTRAL: if( !neutral ) return false; break;
		case RELATIONSHIP_ENEMY: if( !enemy ) return false; break;
		case RELATIONSHIP_ENEMY_OR_NEUTRAL: if( ally ) return false; break;
		case RELATIONSHIP_ALLY: if( !ally ) return false; break;
		case RELATIONSHIP_ALLY_OR_NEUTRAL: if( enemy ) return false; break;
		}
	}
	return FStringNull( m_sensedMaster ) || UTIL_IsMasterTriggered( m_sensedMaster, entity );
}

Vector CTriggerSensor::GetTracePoint( CBaseEntity *entity, const Vector &from ) const
{
	switch( m_traceTo )
	{
	case 1: return entity->Center();
	case 2: return entity->EyePosition();
	case 3: return entity->BodyTarget( from );
	default: return entity->IsBSPModel() ? entity->Center() : entity->GetAbsOrigin();	// the origin of most brushes is 0 0 0
	}
}

void CTriggerSensor::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Vector position = GetAbsOrigin();
	if( !FStringNull( m_position ) && !TryCalcLocus_Position( this, pActivator, STRING( m_position ), position ))
		return;

	// targets are activated afterwards, they can remove and create entities
	std::vector<EHANDLE> found;
	float bestDistance = 0.0f;

	for( CBaseEntity *entity = NULL; ( entity = UTIL_FindEntityInSphere( entity, position, m_radius )) != NULL; )
	{
		if( entity == this || !Accepts( entity ))
			continue;

		const Vector end = GetTracePoint( entity, position );
		if( m_lineBlocked >= 1 && m_lineBlocked <= 4 )
		{
			TraceResult tr;
			UTIL_TraceLine( position, end, m_lineBlocked >= 3 ? dont_ignore_monsters : ignore_monsters,
				m_lineBlocked == 1 || m_lineBlocked == 3 ? ignore_glass : dont_ignore_glass, entity->edict(), &tr );
			if( tr.flFraction != 1.0f )
				continue;
		}

		if( m_policy == POLICY_CLOSEST || m_policy == POLICY_FARTHEST )
		{
			const float distance = ( end - position ).Length();
			if( !found.empty() && ( m_policy == POLICY_CLOSEST ? distance >= bestDistance : distance < bestDistance ))
				continue;
			bestDistance = distance;
			found.clear();
		}
		found.push_back( EHANDLE( entity ));
	}

	for( EHANDLE &entity : found )
	{
		if( entity != NULL )
			UTIL_FireTargets( pev->target, entity, this, USE_TOGGLE );
	}
}
