/*
suggested_schedule.cpp - schedules that the map suggests to a monster, relative to a spot
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "nodes.h"
#include "animation.h"

// distances if the map gives none
#define SPOT_STEP		48.0f
#define SPOT_STEPS		5
#define RETREAT_MIN_DIST	128.0f

bool CBaseMonster::IsFreeToManipulate( void )
{
	if ( !IsAlive() || pev->deadflag != DEAD_NO || m_pCine || m_MonsterState != m_IdealMonsterState )
		return false;
	return m_MonsterState == MONSTERSTATE_IDLE || m_MonsterState == MONSTERSTATE_ALERT || m_MonsterState == MONSTERSTATE_HUNT;
}

bool CBaseMonster::SuggestSchedule( int schedule, CBaseEntity *pSpot, const spot_params_t &params )
{
	if ( !IsAlive() || m_pCine || m_MonsterState == MONSTERSTATE_COMBAT )
	{
		ALERT( at_aiconsole, "%s \"%s\" is busy, it ignores the suggested schedule\n", GetClassname(), GetTargetname( ));
		return false;
	}

	Vector origin = GetAbsOrigin();
	if ( pSpot && !pSpot->CalcPosition( this, &origin ))
	{
		ALERT( at_warning, "%s \"%s\" has no position for a schedule\n", pSpot->GetClassname(), pSpot->GetTargetname( ));
		return false;
	}

	m_suggestedSchedule = schedule;
	m_hSpot = params.positionOnly ? NULL : pSpot;
	m_vecSpot = origin;
	m_spotMinDist = params.minDist;
	m_spotMaxDist = params.maxDist;
	m_spotActivity = params.activity;
	return true;
}

void CBaseMonster::ClearSuggestedSchedule( void )
{
	m_suggestedSchedule = SCHED_NONE;
	if ( m_pSchedule && !strncmp( m_pSchedule->pName, "Spot:", 5 ))
		ClearSchedule();
}

// Starts a suggested schedule as soon as the monster is in a settled state.
void CBaseMonster::StartSuggestedSchedule( void )
{
	if ( m_suggestedSchedule == SCHED_NONE )
		return;
	if ( !IsFreeToManipulate( ))
	{
		// the monster found something more important
		if ( !IsAlive() || m_pCine || m_IdealMonsterState == MONSTERSTATE_COMBAT )
			m_suggestedSchedule = SCHED_NONE;
		return;
	}

	Schedule_t *pSchedule = GetScheduleOfType( m_suggestedSchedule );
	m_suggestedSchedule = SCHED_NONE;
	RouteClear();
	ChangeSchedule( pSchedule );
}

Vector CBaseMonster::SpotPosition( void )
{
	CBaseEntity *pSpot = m_hSpot;
	Vector origin = m_vecSpot;
	if ( pSpot && !pSpot->CalcPosition( this, &origin ))
		origin = m_vecSpot;
	return origin;
}

// Walks straight away from a point or sideways of it, for maps without nodes.
bool CBaseMonster::FindDirectSpotAway( const Vector &vecThreat, float minDist, float maxDist )
{
	Vector away = GetAbsOrigin() - vecThreat;
	away.z = 0.0f;
	const bool onSpot = away.Length() < 1.0f;
	if ( onSpot )
		UTIL_MakeVectorsPrivate( Vector( 0, GetAbsAngles().y, 0 ), away, NULL, NULL );
	away = away.Normalize();

	const Vector right( away.y, -away.x, 0.0f );
	const Vector directions[] = { away, right, -right, -away };
	const int count = onSpot ? 4 : 3;

	for ( int i = 0; i < count; i++ )
	{
		for ( float dist = maxDist; dist >= minDist; dist -= SPOT_STEP )
		{
			const Vector goal = GetAbsOrigin() + directions[i] * dist;
			if ( CheckLocalMove( GetAbsOrigin(), goal, NULL, NULL ) == LOCALMOVE_VALID && MoveToLocation( ACT_WALK, 0, goal ))
				return true;
		}
	}
	return false;
}

// Returns false if the task isn't one of the spot tasks.
bool CBaseMonster::StartSpotTask( const Task_t *pTask )
{
	const Vector spot = SpotPosition();
	bool ok = true;

	switch ( pTask->iTask )
	{
	case TASK_FIND_SPOT_AWAY:
	case TASK_RETREAT_FROM_SPOT:
	{
		const float stepMin = m_spotMinDist > 0.0f ? m_spotMinDist : SPOT_STEP;
		const float stepMax = Q_max( m_spotMaxDist > 0.0f ? m_spotMaxDist : SPOT_STEP * SPOT_STEPS, stepMin );
		CBaseEntity *pSpot = m_hSpot;
		const Vector eyes = ( pSpot && !pSpot->IsBSPModel( )) ? pSpot->pev->view_ofs : g_vecZero;

		ok = false;
		if ( pTask->iTask == TASK_RETREAT_FROM_SPOT )
		{
			const float radius = m_spotMaxDist > 0.0f ? m_spotMaxDist : CoverRadius();
			ok = FindLateralCover( spot, eyes ) || FindCover( spot, eyes, m_spotMinDist, radius )
				|| FindNodeAway( spot, m_spotMinDist > 0.0f ? m_spotMinDist : RETREAT_MIN_DIST, radius );
		}
		else
			ok = FindNodeAway( spot, m_spotMinDist > 0.0f ? m_spotMinDist : 64.0f, m_spotMaxDist > 0.0f ? m_spotMaxDist : 784.0f );
		if ( !ok )
			ok = FindDirectSpotAway( spot, stepMin, stepMax );
		m_flMoveWaitFinished = gpGlobals->time;
		break;
	}
	case TASK_FIND_WAY_TO_SPOT:
	{
		Vector back = GetAbsOrigin() - spot;
		back.z = 0.0f;
		const float distance = back.Length();
		if ( m_spotMinDist > 0.0f && distance <= m_spotMinDist )
			ok = MoveToLocation( ACT_WALK, 0, GetAbsOrigin( )) != FALSE;	// near enough already
		else
			ok = MoveToLocation( ACT_WALK, 0, spot + back.Normalize() * m_spotMinDist ) != FALSE;
		break;
	}
	case TASK_MOVE_SPOT_PATH:
	{
		Activity activity = m_spotActivity != 0 ? (Activity)m_spotActivity : (Activity)(int)pTask->flData;
		if ( LookupActivity( activity ) == ACTIVITY_NOT_AVAILABLE )
			activity = activity == ACT_RUN ? ACT_WALK : ACT_RUN;
		m_movementActivity = pev->movetype == MOVETYPE_FLY && LookupActivity( activity ) == ACTIVITY_NOT_AVAILABLE ? ACT_FLY : activity;
		break;
	}
	case TASK_FACE_SPOT:
		MakeIdealYaw( spot );
		SetTurnActivity();
		return true;	// goes on in RunTask
	default:
		return false;
	}

	if ( ok )
		TaskComplete();
	else
	{
		ALERT( at_aiconsole, "%s \"%s\" finds no way for the suggested schedule\n", GetClassname(), GetTargetname( ));
		TaskFail();
	}
	return true;
}
