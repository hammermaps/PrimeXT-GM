/*
trigger_motion.cpp - sets or changes the place and movement of an entity
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

class CTriggerMotion : public CPointEntity
{
	DECLARE_CLASS( CTriggerMotion, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	enum { MODE_SET = 0, MODE_ROTATE, MODE_ROTATE_ANGLES };	// m_iAngMode
	enum { MODE_ADD = 1, MODE_TURN, MODE_TURN_ANGLES };	// m_iVelMode

	string_t	m_position = 0;
	int	m_positionMode = 0;
	string_t	m_angles = 0;
	int	m_anglesMode = 0;
	string_t	m_velocity = 0;
	int	m_velocityMode = 0;
	string_t	m_avelocity = 0;
	int	m_avelocityMode = 0;
};

LINK_ENTITY_TO_CLASS( trigger_motion, CTriggerMotion );

BEGIN_DATADESC( CTriggerMotion )
	DEFINE_KEYFIELD( m_position, FIELD_STRING, "m_iszPosition" ),
	DEFINE_KEYFIELD( m_positionMode, FIELD_INTEGER, "m_iPosMode" ),
	DEFINE_KEYFIELD( m_angles, FIELD_STRING, "m_iszAngles" ),
	DEFINE_KEYFIELD( m_anglesMode, FIELD_INTEGER, "m_iAngMode" ),
	DEFINE_KEYFIELD( m_velocity, FIELD_STRING, "m_iszVelocity" ),
	DEFINE_KEYFIELD( m_velocityMode, FIELD_INTEGER, "m_iVelMode" ),
	DEFINE_KEYFIELD( m_avelocity, FIELD_STRING, "m_iszAVelocity" ),
	DEFINE_KEYFIELD( m_avelocityMode, FIELD_INTEGER, "m_iAVelMode" ),
END_DATADESC()

void CTriggerMotion::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "m_iszPosition" ))
		m_position = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iPosMode" ))
		m_positionMode = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszAngles" ))
		m_angles = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iAngMode" ))
		m_anglesMode = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszVelocity" ))
		m_velocity = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iVelMode" ))
		m_velocityMode = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszAVelocity" ))
		m_avelocity = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iAVelMode" ))
		m_avelocityMode = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

// angles of a direction look up with a positive pitch, view angles down
static Vector TurnVelocity( const Vector &velocity, Vector turn )
{
	Vector angles = UTIL_VecToAngles( velocity ) + turn;
	angles.x = -angles.x;
	UTIL_MakeVectors( angles );
	return gpGlobals->v_forward * velocity.Length();
}

void CTriggerMotion::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *entity = FStringNull( pev->target ) ? NULL : UTIL_FindEntityByTargetname( NULL, GetTarget(), pActivator );
	Vector change;

	if( !entity )
	{
		ALERT( at_error, "trigger_motion \"%s\": no entity \"%s\"\n", GetTargetname(), GetTarget( ));
		return;
	}

	if( !FStringNull( m_position ))
	{
		const bool offset = m_positionMode == 1;
		if( offset ? TryCalcLocus_Velocity( this, pActivator, STRING( m_position ), change ) : TryCalcLocus_Position( this, pActivator, STRING( m_position ), change ))
		{
			if( offset )
				change += entity->GetAbsOrigin();
			entity->Teleport( &change, NULL, NULL );
			ClearBits( entity->pev->flags, FL_ONGROUND );
		}
	}

	if( !FStringNull( m_angles ) && TryCalcLocus_Velocity( this, pActivator, STRING( m_angles ), change ))
	{
		if( m_anglesMode != MODE_ROTATE_ANGLES )
			change = UTIL_VecToAngles( change );
		if( m_anglesMode != MODE_SET )
			change += entity->GetAbsAngles();
		entity->Teleport( NULL, &change, NULL );
	}

	if( !FStringNull( m_velocity ) && TryCalcLocus_Velocity( this, pActivator, STRING( m_velocity ), change ))
	{
		const Vector velocity = entity->GetAbsVelocity();
		switch( m_velocityMode )
		{
		case MODE_ADD: change += velocity; break;
		case MODE_TURN: change = TurnVelocity( velocity, UTIL_VecToAngles( change )); break;
		case MODE_TURN_ANGLES: change = TurnVelocity( velocity, change ); break;
		}
		entity->SetAbsVelocity( change );
		if( entity->m_iActorType == ACTOR_DYNAMIC )
			WorldPhysic->SetVelocity( entity, change );
		if( change.z > 0.0f )
			ClearBits( entity->pev->flags, FL_ONGROUND );
	}

	if( !FStringNull( m_avelocity ) && TryCalcLocus_Velocity( this, pActivator, STRING( m_avelocity ), change ))
		entity->SetLocalAvelocity( m_avelocityMode == 1 ? entity->GetLocalAvelocity() + change : change );
}
