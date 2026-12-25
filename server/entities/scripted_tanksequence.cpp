/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#include "scripted_tanksequence.h"
#include "base_tank.h"
#include "key_reader.h"

#define SF_TSEQ_DUMPPLAYER	1
#define SF_TSEQ_REPEATABLE	2

LINK_ENTITY_TO_CLASS( scripted_tanksequence, CTankSequence );

BEGIN_DATADESC( CTankSequence )
	DEFINE_FIELD( m_iszEntity, FIELD_STRING ),
	DEFINE_FIELD( m_iszEnemy, FIELD_STRING ),
	DEFINE_FIELD( m_iUntil, FIELD_INTEGER ),
	DEFINE_FIELD( m_iTurn, FIELD_INTEGER ),
	DEFINE_FIELD( m_iShoot, FIELD_INTEGER ),
	DEFINE_FIELD( m_iActive, FIELD_INTEGER ),
	DEFINE_FIELD( m_iControllable, FIELD_INTEGER ),
	DEFINE_FIELD( m_iLaserSpot, FIELD_INTEGER ),
	DEFINE_FIELD( m_flDuration, FIELD_FLOAT ),
	DEFINE_FIELD( m_hTank, FIELD_EHANDLE ),
	DEFINE_FUNCTION( EndThink ),
	DEFINE_FUNCTION( TimeOutThink ),
END_DATADESC()

void CTankSequence::KeyValue( KeyValueData *pkvd )
{
	if ( ReadStringKey( pkvd, "m_iszEntity", m_iszEntity ) || ReadStringKey( pkvd, "m_iszEnemy", m_iszEnemy )
		|| ReadKey( pkvd, "m_iUntil", m_iUntil ) || ReadKey( pkvd, "m_iTurn", m_iTurn ) || ReadKey( pkvd, "m_iShoot", m_iShoot )
		|| ReadKey( pkvd, "m_iActive", m_iActive ) || ReadKey( pkvd, "m_iControllable", m_iControllable )
		|| ReadKey( pkvd, "m_iLaserSpot", m_iLaserSpot ) || ReadKey( pkvd, "m_fDuration", m_flDuration ))
		return;
	BaseClass::KeyValue( pkvd );
}

void CTankSequence::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !ShouldToggle( useType, m_hTank != NULL ))
		return;

	if ( m_hTank != NULL )
	{
		Stop();	// ends before its condition is met
		return;
	}

	CBaseEntity *entity = UTIL_FindEntityByTargetname( NULL, STRING( m_iszEntity ));
	if ( !entity || !entity->IsTank( ))
	{
		ALERT( at_error, "scripted_tanksequence \"%s\": there is no tank \"%s\"\n", GetTargetname(), STRING( m_iszEntity ));
		return;
	}
	Start( (CBaseTank *)entity );
}

CBaseEntity *CTankSequence::FindEnemy( CBaseTank *tank )
{
	if ( FStringNull( m_iszEnemy ))
		return tank->FindTarget();

	// a corpse can still have the name of its successor
	CBaseEntity *enemy = NULL;
	while (( enemy = UTIL_FindEntityByTargetname( enemy, STRING( m_iszEnemy ))) != NULL )
	{
		if ( !enemy->MyMonsterPointer() || enemy->IsAlive( ))
			return enemy;
	}
	enemy = UTIL_FindEntityGeneric( STRING( m_iszEnemy ), tank->GetAbsOrigin(), tank->MaxRange() > 0.0f ? tank->MaxRange() : 8192.0f );
	return enemy && ( !enemy->MyMonsterPointer() || enemy->IsAlive( )) ? enemy : NULL;
}

void CTankSequence::Start( CBaseTank *tank )
{
	if ( tank->Sequence( ))
		return;

	CBaseEntity *enemy = NULL;
	if ( m_iTurn == TURN_ENEMY && !( enemy = FindEnemy( tank )))
	{
		ALERT( at_aiconsole, "scripted_tanksequence \"%s\": there is no enemy\n", GetTargetname( ));
		return;
	}

	if ( CFuncTankControls *controls = tank->Controls( ))
	{
		if ( !FBitSet( pev->spawnflags, SF_TSEQ_DUMPPLAYER ))
			return;
		tank->StopControl( controls );
		controls->TankLost();	// the player gets the weapon back
	}

	m_hTank = tank;
	tank->StartSequence( this, enemy );
	tank->SetSequenceFire( m_iShoot == SHOOT_ALWAYS );
	if ( m_flDuration > 0.0f )
	{
		SetThink( &CTankSequence::TimeOutThink );
		SetNextThink( m_flDuration );
	}
}

void CTankSequence::FacingNotify( void )
{
	if ( m_iUntil == UNTIL_FACING )
	{
		SetThink( &CTankSequence::EndThink );
		SetNextThink( 0.0f );
	}
	else if ( m_iShoot == SHOOT_FACING && m_hTank != NULL )
	{
		Tank()->SetSequenceFire( TRUE );
	}
}

void CTankSequence::DeadEnemyNotify( void )
{
	if ( m_iUntil == UNTIL_DEATH )
	{
		SetThink( &CTankSequence::EndThink );
		SetNextThink( 0.0f );
	}
}

void CTankSequence::EndThink( void )
{
	const string_t target = pev->target;
	Stop();
	UTIL_FireTargets( target, this, this, USE_TOGGLE );
}

void CTankSequence::TimeOutThink( void )
{
	const string_t target = pev->netname;
	Stop();
	UTIL_FireTargets( target, this, this, USE_TOGGLE );
}

bool CTankSequence::Changed( int change, bool current )
{
	return change == CHANGE_TOGGLE || ( change == CHANGE_ON && !current ) || ( change == CHANGE_OFF && current );
}

void CTankSequence::Stop( void )
{
	SetThink( NULL );
	DontThink();

	CBaseTank *tank = Tank();
	m_hTank = NULL;
	if ( tank )
	{
		if ( m_iShoot == SHOOT_ONCE )
			tank->FireOnce();
		if ( Changed( m_iLaserSpot, FBitSet( tank->pev->spawnflags, SF_TANK_LASERSPOT ) != 0 ))
			tank->pev->spawnflags ^= SF_TANK_LASERSPOT;
		if ( Changed( m_iControllable, FBitSet( tank->pev->spawnflags, SF_TANK_CANCONTROL ) != 0 ))
			tank->pev->spawnflags ^= SF_TANK_CANCONTROL;
		if ( Changed( m_iActive, tank->IsActive() != FALSE ))
		{
			if ( tank->IsActive( ))
				tank->TankDeactivate();
			else
				tank->TankActivate();
		}
		tank->StopSequence();
	}

	if ( !FBitSet( pev->spawnflags, SF_TSEQ_REPEATABLE ))
		UTIL_Remove( this );
}
