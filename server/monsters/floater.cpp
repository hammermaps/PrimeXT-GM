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
// The floater drifts towards its enemy, swells and bursts. Ported from halflife-featureful.

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "soundent.h"
#include "scripted_sequence.h"
#include "studio.h"
#include "weapons.h"
#include "entity_sounds.h"
#include "skill_values.h"
#include "visuals.h"

// silent unless sound/soundscripts.json gives them files
static const sound_script_default_t SOUND_HOOK_FLOATER_ALERT = { "Floater.Alert", CHAN_VOICE, {} };
static const sound_script_default_t SOUND_HOOK_FLOATER_IDLE = { "Floater.Idle", CHAN_VOICE, {} };

#define bits_MEMORY_FLOATER_PROVOKED	bits_MEMORY_CUSTOM1

static const sound_script_default_t SOUND_PAIN = { "Floater.Pain", CHAN_VOICE,
	{ "floater/floater_pain1.wav", "floater/floater_pain2.wav", "floater/floater_pain3.wav" }, { 95, 105 } };
static const sound_script_default_t SOUND_HOWL = { "Floater.Howl", CHAN_VOICE,
	{ "floater/floater_howl.wav" }, { 95, 105 }, 1.0f, 0.7f };
static const sound_script_default_t SOUND_BLOAT = { "Floater.Bloat", CHAN_ITEM,
	{ "floater/floater_spinup.wav" } };
static const sound_script_default_t SOUND_EXPLODE = { "Floater.Explode", CHAN_BODY,
	{ "weapons/splauncher_impact.wav" } };

static const visual_default_t VISUAL_BLOW = visual_default_t( "Floater.Blow" ).Model( "sprites/spore_exp_01.spr" )
	.RenderMode( kRenderTransAdd ).Scale( 2.0f ).Alpha( 120 );
static const visual_default_t VISUAL_BLOW_ALT = visual_default_t( "Floater.BlowAlt" ).Model( "sprites/spore_exp_c_01.spr" )
	.RenderMode( kRenderTransAdd ).Scale( 2.0f ).Alpha( 120 );
static const visual_default_t VISUAL_SPRAY = visual_default_t( "Floater.BlowSpray" ).Model( "sprites/tinyspit.spr" )
	.RenderMode( kRenderTransAlpha ).Alpha( 255 );
static const visual_default_t VISUAL_LIGHT = visual_default_t( "Floater.BlowLight" )
	.Radius( 120.0f ).Color( 60, 180, 0 ).Life( 2.0f ).Decay( 120.0f );

class CFloater : public CBaseMonster
{
	DECLARE_CLASS( CFloater, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_ALIEN_MONSTER; }
	void SetYawSpeed( void ) override { pev->yaw_speed = 120; }
	int IRelationship( CBaseEntity *pTarget ) override;
	int ISoundMask( void ) override;
	float HearingSensitivity( void ) override { return IsProvoked() ? 1.0f : 0.6f; }

	void PainSound( void ) override;
	void AlertSound( void ) override { EmitSoundScript( "Floater.Alert" ); }
	void IdleSound( void ) override { EmitSoundScript( "Floater.Idle" ); }
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;
	void GibMonster( void ) override;

	BOOL CheckRangeAttack1( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckRangeAttack2( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckMeleeAttack1( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckMeleeAttack2( float flDot, float flDist ) override { return FALSE; }

	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;
	void RunTask( Task_t *pTask ) override;
	void PrescheduleThink( void ) override;
	void SetActivity( Activity NewActivity ) override;
	int SequenceForActivity( Activity activity ) override { return LookupSequence( "idle1" ); }	// the model has only one

	int CheckLocalMove( const Vector &vecStart, const Vector &vecEnd, CBaseEntity *pTarget, float *pflDist ) override;
	void MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval ) override;
	BOOL ShouldAdvanceRoute( float flWaypointDist ) override { return flWaypointDist <= 32.0f; }

	void EXPORT FloaterTouch( CBaseEntity *pOther );
	void EXPORT FloaterUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	bool IsProvoked( void ) { return !FBitSet( pev->spawnflags, SF_MONSTER_WAIT_UNTIL_PROVOKED ) || HasMemory( bits_MEMORY_FLOATER_PROVOKED ); }
	bool IsBloating( void ) const { return m_flBloatTime > 0.0f; }
	void Provoke( bool alertOthers );
	void StartBloating( void );
	void Explode( void );

	float	m_flBloatTime;		// when it started to swell, 0: not yet
	float	m_flScale;		// before swelling
	float	m_flNextHowlTime;
	float	m_flNextPainTime;
	Vector	m_vecDrift;
	bool	m_fExploded;
};

LINK_ENTITY_TO_CLASS( monster_floater, CFloater );

BEGIN_DATADESC( CFloater )
	DEFINE_FIELD( m_flBloatTime, FIELD_TIME ),
	DEFINE_FIELD( m_flScale, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextHowlTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextPainTime, FIELD_TIME ),
	DEFINE_FIELD( m_vecDrift, FIELD_VECTOR ),
	DEFINE_FIELD( m_fExploded, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( FloaterTouch ),
	DEFINE_FUNCTION( FloaterUse ),
END_DATADESC()

static Task_t tlFloaterChaseEnemy[] =
{
	{ TASK_SET_FAIL_SCHEDULE,	(float)SCHED_CHASE_ENEMY_FAILED },
	{ TASK_GET_PATH_TO_ENEMY,	64.0f },
	{ TASK_WAIT_FOR_MOVEMENT,	0.0f },
};

static Schedule_t slFloaterChaseEnemy[] =
{
	{
		tlFloaterChaseEnemy,
		ARRAYSIZE( tlFloaterChaseEnemy ),
		bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_TASK_FAILED,
		0,
		"FloaterChaseEnemy"
	},
};

static Task_t tlFloaterFail[] =
{
	{ TASK_STOP_MOVING,	0.0f },
	{ TASK_WAIT,		0.5f },
	{ TASK_WAIT_PVS,	0.0f },
};

static Schedule_t slFloaterFail[] =
{
	{
		tlFloaterFail,
		ARRAYSIZE( tlFloaterFail ),
		0,
		0,
		"FloaterFail"
	},
};

DEFINE_CUSTOM_SCHEDULES( CFloater )
{
	slFloaterChaseEnemy,
	slFloaterFail,
};

IMPLEMENT_CUSTOM_SCHEDULES( CFloater, CBaseMonster );

void CFloater::Precache( void )
{
	PrecacheSoundScript( SOUND_HOOK_FLOATER_ALERT ); PrecacheSoundScript( SOUND_HOOK_FLOATER_IDLE );
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : "models/floater.mdl" );

	for( const sound_script_default_t *sound : { &SOUND_PAIN, &SOUND_HOWL, &SOUND_BLOAT, &SOUND_EXPLODE } )
		PrecacheSoundScript( *sound );
	for( const visual_default_t *visual : { &VISUAL_BLOW, &VISUAL_BLOW_ALT, &VISUAL_SPRAY, &VISUAL_LIGHT } )
		PrecacheVisual( *visual );
}

void CFloater::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/floater.mdl" );
	UTIL_SetSize( pev, Vector( -16.0f, -16.0f, 0.0f ), Vector( 16.0f, 16.0f, 36.0f ));

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_FLY;
	SetBits( pev->flags, FL_FLY );
	m_bloodColor = BLOOD_COLOR_YELLOW;
	pev->effects = 0;
	if( !pev->health )
		pev->health = GetSkillValue( "floater_health" );
	pev->view_ofs = Vector( 0.0f, 0.0f, -2.0f );
	m_flFieldOfView = VIEW_FIELD_FULL;
	m_MonsterState = MONSTERSTATE_NONE;
	m_flScale = pev->scale > 0.0f ? pev->scale : 1.0f;

	MonsterInit();
	pev->view_ofs = Vector( 0.0f, 0.0f, -2.0f );

	SetTouch( &CFloater::FloaterTouch );
	SetUse( &CFloater::FloaterUse );
}

int CFloater::ISoundMask( void )
{
	int bits = bits_SOUND_WORLD | bits_SOUND_COMBAT | bits_SOUND_DANGER;
	if( IsProvoked( ))
		bits |= bits_SOUND_PLAYER;
	return bits;
}

int CFloater::IRelationship( CBaseEntity *pTarget )
{
	if( !IsProvoked() && pTarget && pTarget->IsPlayer( ))
		return R_NO;
	return CBaseMonster::IRelationship( pTarget );
}

void CFloater::Provoke( bool alertOthers )
{
	if( IsProvoked( ))
		return;

	Remember( bits_MEMORY_FLOATER_PROVOKED );
	if( m_pCine && m_pCine->CanInterrupt( ))
	{
		CineCleanup();
		ClearSchedule();
	}

	if( !alertOthers || FStringNull( pev->netname ))
		return;

	// the others of the same name get angry too
	CBaseEntity *pEntity = NULL;
	while(( pEntity = UTIL_FindEntityByString( pEntity, "netname", STRING( pev->netname ))) != NULL )
	{
		if( pEntity != this && FClassnameIs( pEntity->pev, STRING( pev->classname )))
			static_cast<CFloater *>( pEntity )->Provoke( false );
	}
}

// Whoever stands on it makes it burst
void CFloater::FloaterTouch( CBaseEntity *pOther )
{
	if( !pOther->IsPlayer() || IRelationship( pOther ) == R_AL || pOther->pev->groundentity != edict( ))
		return;
	TakeDamage( pev, pev, pev->health, DMG_GENERIC );
}

void CFloater::FloaterUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	StartBloating();
	SetUse( NULL );
}

void CFloater::PainSound( void )
{
	if( gpGlobals->time < m_flNextPainTime )
		return;
	EmitSoundScript( "Floater.Pain" );
	m_flNextPainTime = gpGlobals->time + 1.5f;
}

int CFloater::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	Provoke( true );
	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CFloater::Killed( entvars_t *pevAttacker, int iGib )
{
	STOP_SOUND( edict(), CHAN_VOICE, "floater/floater_howl.wav" );
	// before the rest, the explosion can hit it again
	const bool explode = !m_fExploded;
	m_fExploded = true;
	CBaseMonster::Killed( pevAttacker, GIB_ALWAYS );
	if( explode )
		Explode();
}

void CFloater::GibMonster( void )
{
	STOP_SOUND( edict(), CHAN_ITEM, "floater/floater_spinup.wav" );
	CBaseMonster::GibMonster();
}

void CFloater::Explode( void )
{
	const Vector origin = GetAbsOrigin() + Vector( 0.0f, 0.0f, 32.0f );

	SendVisualSpray( origin, Vector( 0.0f, 0.0f, 1.0f ), GetVisual( VISUAL_SPRAY ), 25, 15, 500 );
	SendVisualSprite( origin, GetVisual( RANDOM_LONG( 0, 1 ) ? VISUAL_BLOW : VISUAL_BLOW_ALT ));
	SendVisualLight( origin, GetVisual( VISUAL_LIGHT ));
	EmitSoundScript( "Floater.Explode" );

	const float damage = GetSkillValue( "floater_explode" );
	::RadiusDamage( origin, pev, pev, damage, damage * 2.5f, Classify(), DMG_BLAST | DMG_ACID );
}

void CFloater::StartBloating( void )
{
	if( IsBloating( ))
		return;
	m_flBloatTime = gpGlobals->time;
	EmitSoundScript( "Floater.Bloat" );
}

void CFloater::PrescheduleThink( void )
{
	if( IsMoving() && gpGlobals->time >= m_flNextHowlTime && !FBitSet( pev->spawnflags, SF_MONSTER_GAG ) && !RANDOM_LONG( 0, 10 ))
	{
		EmitSoundScript( "Floater.Howl" );
		m_flNextHowlTime = gpGlobals->time + 5.0f;
	}

	if( IsBloating( ))
	{
		const float duration = GetSkillValue( "floater_bloat_time" );
		const float fraction = bound( 0.0f, ( gpGlobals->time - m_flBloatTime ) / duration, 1.0f );
		pev->scale = m_flScale * ( 1.0f + 0.5f * fraction );
		m_flGroundSpeed = GetSkillValue( "floater_basespeed" ) + GetSkillValue( "floater_extraspeed" ) * fraction;

		if( gpGlobals->time >= m_flBloatTime + duration )
		{
			TakeDamage( pev, pev, pev->health, DMG_GENERIC );
			return;
		}
	}
	CBaseMonster::PrescheduleThink();
}

void CFloater::RunTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_WAIT_FOR_MOVEMENT && m_hEnemy != NULL )
	{
		MakeIdealYaw( m_vecEnemyLKP );
		ChangeYaw( pev->yaw_speed );
		if(( m_hEnemy->Center() - GetAbsOrigin( )).Length() < GetSkillValue( "floater_bloat_distance" ))
			StartBloating();
	}
	CBaseMonster::RunTask( pTask );
}

Schedule_t *CFloater::GetSchedule( void )
{
	if( HasConditions( bits_COND_HEAR_SOUND ) && !IsProvoked( ))
	{
		CSound *pSound = PBestSound();
		if( pSound && FBitSet( pSound->m_iType, bits_SOUND_DANGER | bits_SOUND_COMBAT ))
			Provoke( true );
	}

	if( m_MonsterState == MONSTERSTATE_COMBAT && !HasConditions( bits_COND_ENEMY_DEAD ))
		return GetScheduleOfType( SCHED_CHASE_ENEMY );
	return CBaseMonster::GetSchedule();
}

Schedule_t *CFloater::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_CHASE_ENEMY:
		return slFloaterChaseEnemy;
	case SCHED_FAIL:
		return slFloaterFail;
	case SCHED_CHASE_ENEMY_FAILED:
		return slFloaterFail;
	}
	return CBaseMonster::GetScheduleOfType( Type );
}

void CFloater::SetActivity( Activity NewActivity )
{
	CBaseMonster::SetActivity( NewActivity );
	if( !IsBloating( ))
		m_flGroundSpeed = GetSkillValue( "floater_basespeed" );
}

int CFloater::CheckLocalMove( const Vector &vecStart, const Vector &vecEnd, CBaseEntity *pTarget, float *pflDist )
{
	const Vector lift( 0.0f, 0.0f, 18.0f );
	TraceResult tr;
	UTIL_TraceHull( vecStart + lift, vecEnd + lift, dont_ignore_monsters, head_hull, edict(), &tr );

	if( pflDist )
		*pflDist = ( tr.vecEndPos - lift - vecStart ).Length();

	if( tr.fStartSolid || tr.flFraction < 1.0f )
		return ( pTarget && pTarget->edict() == gpGlobals->trace_ent ) ? LOCALMOVE_VALID : LOCALMOVE_INVALID;
	return LOCALMOVE_VALID;
}

void CFloater::MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval )
{
	if( m_IdealActivity != m_movementActivity )
		m_IdealActivity = m_movementActivity;

	// turns slowly into the new direction
	m_vecDrift = m_vecDrift * 0.8f + vecDir * ( m_flGroundSpeed * 0.2f );
	UTIL_MoveToOrigin( edict(), GetAbsOrigin() + m_vecDrift, m_vecDrift.Length() * flInterval, MOVE_STRAFE );
	SetAbsOrigin( pev->origin );
}
