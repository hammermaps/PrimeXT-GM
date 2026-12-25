/*
env_modeltrain.cpp - model that moves along a path like func_train
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "func_train.h"

class CModelTrain : public CFuncTrain
{
	DECLARE_CLASS( CModelTrain, CFuncTrain );
public:
	void Precache( void );
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void OnMove( bool moving ) override;

	DECLARE_DATADESC();

private:
	enum { TURN_FULL = 0, TURN_YAW, TURN_NONE };

	void SetAnimation( string_t sequence, float framerate );

	string_t	m_iszIdle, m_iszMove;
	float	m_flIdleRate, m_flMoveRate;
	int		m_iTurnPolicy;
};

LINK_ENTITY_TO_CLASS( env_modeltrain, CModelTrain );

BEGIN_DATADESC( CModelTrain )
	DEFINE_KEYFIELD( m_iszIdle, FIELD_STRING, "idle_sequence" ),
	DEFINE_KEYFIELD( m_iszMove, FIELD_STRING, "move_sequence" ),
	DEFINE_KEYFIELD( m_flIdleRate, FIELD_FLOAT, "idle_framerate" ),
	DEFINE_KEYFIELD( m_flMoveRate, FIELD_FLOAT, "move_framerate" ),
	DEFINE_KEYFIELD( m_iTurnPolicy, FIELD_INTEGER, "turn_policy" ),
END_DATADESC()

void CModelTrain::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "idle_sequence" ))
		m_iszIdle = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "move_sequence" ))
		m_iszMove = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "idle_framerate" ))
		m_flIdleRate = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "move_framerate" ))
		m_flMoveRate = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "turn_policy" ))
		m_iTurnPolicy = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CModelTrain::Precache( void )
{
	PRECACHE_MODEL( GetModel( ));
	BaseClass::Precache();
}

void CModelTrain::Spawn( void )
{
	if( FStringNull( pev->model ))
	{
		ALERT( at_error, "%s %s has no model\n", GetClassname(), GetTargetname( ));
		UTIL_Remove( this );
		return;
	}

	BaseClass::Spawn();
	if( pev->solid == SOLID_BSP )
		pev->solid = SOLID_BBOX;

	Vector mins, maxs;
	SetAnimation( m_iszIdle, m_flIdleRate );
	if( ExtractBbox( pev->sequence, mins, maxs ))
	{
		const float scale = pev->scale > 0.0f ? pev->scale : 1.0f;
		UTIL_SetSize( pev, mins * scale, maxs * scale );
	}
	RelinkEntity( TRUE );
}

// the client plays the sequence, the server only selects it
void CModelTrain::SetAnimation( string_t sequence, float framerate )
{
	const int number = FStringNull( sequence ) ? 0 : LookupSequence( STRING( sequence ));
	if( number < 0 )
		ALERT( at_error, "%s %s: no sequence %s\n", GetClassname(), GetTargetname(), STRING( sequence ));

	if( pev->sequence != Q_max( number, 0 ) || pev->animtime == 0.0f )
	{
		pev->sequence = Q_max( number, 0 );
		pev->frame = 0.0f;
		pev->animtime = gpGlobals->time;
	}
	pev->framerate = framerate > 0.0f ? framerate : 1.0f;
}

void CModelTrain::OnMove( bool moving )
{
	if( !moving )
	{
		SetAnimation( m_iszIdle, m_flIdleRate );
		return;
	}

	SetAnimation( FStringNull( m_iszMove ) ? m_iszIdle : m_iszMove, m_flMoveRate );
	const Vector dir = GetLocalVelocity();
	if( m_iTurnPolicy == TURN_NONE || dir == g_vecZero )
		return;

	Vector angles = UTIL_VecToAngles( dir );
	if( m_iTurnPolicy == TURN_YAW )
		angles = Vector( GetLocalAngles().x, angles.y, GetLocalAngles().z );
	SetLocalAngles( angles );
}
