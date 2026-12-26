/*
trigger_jump.cpp - throws players and objects to a position
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "triggers.h"
#include "player.h"
#include "game.h"
#include "locus.h"
#include "entity_sounds.h"

// silent until the file sound/soundscripts.json sets waves
static const sound_script_default_t SOUND_SELF = { "TriggerJump.Self", CHAN_ITEM, {} };
static const sound_script_default_t SOUND_OTHER = { "TriggerJump.Other", CHAN_AUTO, {} };

class CTriggerJump : public CBaseTrigger
{
	DECLARE_CLASS( CTriggerJump, CBaseTrigger );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Precache( void ) override;
	void Spawn( void ) override;
	void JumpTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();

private:
	float	m_jumpHeight = 0.0f;
	string_t	m_onJump = 0;
};

LINK_ENTITY_TO_CLASS( trigger_jump, CTriggerJump );

BEGIN_DATADESC( CTriggerJump )
	DEFINE_KEYFIELD( m_jumpHeight, FIELD_FLOAT, "height" ),
	DEFINE_KEYFIELD( m_onJump, FIELD_STRING, "trigger_on_jump" ),
	DEFINE_FUNCTION( JumpTouch ),
END_DATADESC()

void CTriggerJump::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "height" ))
		m_jumpHeight = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trigger_on_jump" ))
		m_onJump = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerJump::Precache( void )
{
	PrecacheSoundScript( SOUND_SELF );
	PrecacheSoundScript( SOUND_OTHER );
}

void CTriggerJump::Spawn( void )
{
	Precache();
	InitTrigger();
	SetTouch( &CTriggerJump::JumpTouch );
}

void CTriggerJump::JumpTouch( CBaseEntity *pOther )
{
	if( FStringNull( pev->target ) || pOther->m_flJumpPadTime > gpGlobals->time || !CanTouch( pOther ) || IsLockedByMaster( pOther ))
		return;

	Vector target;
	if( !TryCalcLocus_Position( this, pOther, GetTarget(), target ))
		return;

	const Vector start = pOther->GetAbsOrigin();
	const float gravity = Q_max( g_psv_gravity->value * ( pOther->pev->gravity > 0.0f ? pOther->pev->gravity : 1.0f ), 1.0f );
	const float height = m_jumpHeight > 0.0f ? m_jumpHeight : Q_max( target.z - start.z, 0.0f ) + pOther->pev->maxs.z + 16.0f;

	// time up to the highest point and down to the target
	const float timeUp = sqrt( 2.0f * height / gravity );
	const float timeDown = sqrt( 2.0f * Q_max( start.z + height - target.z, 0.0f ) / gravity );
	if( timeUp < 0.1f )
		return;

	Vector velocity = ( target - start ) / ( timeUp + timeDown );
	velocity.z = gravity * timeUp;

	// it stays inside for some time after the start
	pOther->m_flJumpPadTime = gpGlobals->time + 0.2f;
	ClearBits( pOther->pev->flags, FL_ONGROUND );
	pOther->SetAbsVelocity( velocity );
	if( pOther->m_iActorType == ACTOR_DYNAMIC )
		WorldPhysic->SetVelocity( pOther, velocity );
	if( pOther->IsPlayer( ))
		((CBasePlayer *)pOther)->SetAnimation( PLAYER_JUMP );

	EmitSoundScript( SOUND_SELF.name );
	pOther->EmitSoundScript( SOUND_OTHER.name );
	UTIL_FireTargets( m_onJump, pOther, this, USE_TOGGLE );
}
