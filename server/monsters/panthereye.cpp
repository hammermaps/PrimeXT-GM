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
// The panthereye, an animal of Xen with claws that leaps at its prey. Ported from halflife-featureful.

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "squadmonster.h"
#include "entity_sounds.h"
#include "skill_values.h"
#include "../entity_templates.h"

// silent unless sound/soundscripts.json gives them files
static const sound_script_default_t SOUND_HOOK_PANTHEREYE_ALERT = { "PantherEye.Alert", CHAN_VOICE, {} };
static const sound_script_default_t SOUND_HOOK_PANTHEREYE_PAIN = { "PantherEye.Pain", CHAN_VOICE, {} };

enum
{
	PANTHEREYE_AE_STRIKE_LEFT = 1,
	PANTHEREYE_AE_STRIKE_RIGHT_LOW = 2,
	PANTHEREYE_AE_STRIKE_RIGHT_HIGH = 3,
};

constexpr float PANTHEREYE_MELEE_DISTANCE = 84.0f;
constexpr float PANTHEREYE_LEAP_SPEED = 650.0f;
constexpr float PANTHEREYE_LEAP_HEIGHT = 120.0f;
constexpr float PANTHEREYE_LEAP_DELAY = 3.5f;	// seconds between two leaps
constexpr float PANTHEREYE_LEAP_FRAME = 120.0f;	// of 255, when it takes off

static const sound_script_default_t SOUND_IDLE = { "PantherEye.Idle", CHAN_VOICE,
	{ "panthereye/pa_idle1.wav", "panthereye/pa_idle2.wav", "panthereye/pa_idle3.wav", "panthereye/pa_idle4.wav" }, { 95, 105 } };
static const sound_script_default_t SOUND_DIE = { "PantherEye.Die", CHAN_VOICE,
	{ "panthereye/pa_death1.wav" } };
static const sound_script_default_t SOUND_ATTACK = { "PantherEye.Attack", CHAN_VOICE,
	{ "panthereye/pa_attack1.wav" } };

class CPantherEye : public CSquadMonster
{
	DECLARE_CLASS( CPantherEye, CSquadMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_ALIEN_MONSTER; }
	bool IsDisplaceable( void ) const override { return true; }
	void SetYawSpeed( void ) override { pev->yaw_speed = 90; }
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;

	void AlertSound( void ) override { EmitSoundScript( "PantherEye.Alert" ); }
	void PainSound( void ) override { EmitSoundScript( "PantherEye.Pain" ); }
	void IdleSound( void ) override { EmitSoundScript( "PantherEye.Idle" ); }
	void DeathSound( void ) override { EmitSoundScript( "PantherEye.Die" ); }

	BOOL CheckRangeAttack1( float flDot, float flDist ) override;
	BOOL CheckRangeAttack2( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckMeleeAttack1( float flDot, float flDist ) override;
	BOOL CheckMeleeAttack2( float flDot, float flDist ) override { return FALSE; }

	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	void EXPORT LeapTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	void Strike( float roll, float toRight, float forward, float up );
	void Leap( void );

	float	m_flNextLeapTime;
	bool	m_fLeaping;
	bool	m_fLeapHit;	// has to slow down
};

LINK_ENTITY_TO_CLASS( monster_panthereye, CPantherEye );
LINK_ENTITY_TO_CLASS( monster_panther, CPantherEye );

BEGIN_DATADESC( CPantherEye )
	DEFINE_FIELD( m_flNextLeapTime, FIELD_TIME ),
	DEFINE_FIELD( m_fLeaping, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fLeapHit, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( LeapTouch ),
END_DATADESC()

static Task_t tlPantherRangeAttack1[] =
{
	{ TASK_STOP_MOVING,	0.0f },
	{ TASK_FACE_IDEAL,	0.0f },
	{ TASK_RANGE_ATTACK1,	0.0f },
	{ TASK_SET_ACTIVITY,	(float)ACT_IDLE },
	{ TASK_FACE_IDEAL,	0.0f },
	{ TASK_WAIT_RANDOM,	0.5f },
};

static Schedule_t slPantherRangeAttack1[] =
{
	{
		tlPantherRangeAttack1,
		ARRAYSIZE( tlPantherRangeAttack1 ),
		bits_COND_ENEMY_OCCLUDED,
		0,
		"PantherRangeAttack1"
	},
};

DEFINE_CUSTOM_SCHEDULES( CPantherEye )
{
	slPantherRangeAttack1,
};

IMPLEMENT_CUSTOM_SCHEDULES( CPantherEye, CSquadMonster );

void CPantherEye::Precache( void )
{
	PrecacheSoundScript( SOUND_HOOK_PANTHEREYE_ALERT ); PrecacheSoundScript( SOUND_HOOK_PANTHEREYE_PAIN );
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : "models/panthereye.mdl" );

	PrecacheSoundScript( SOUND_IDLE );
	PrecacheSoundScript( SOUND_DIE );
	PrecacheSoundScript( SOUND_ATTACK );
	PrecacheSoundScript( "PantherEye.LeapAttack", SOUND_ATTACK );
	PrecacheSoundScript( "PantherEye.AttackHit", SOUND_NPC_ATTACK_HIT );
	PrecacheSoundScript( "PantherEye.AttackMiss", SOUND_NPC_ATTACK_MISS );
}

void CPantherEye::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/panthereye.mdl" );
	UTIL_SetSize( pev, Vector( -24.0f, -24.0f, 0.0f ), Vector( 24.0f, 24.0f, 64.0f ));

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	pev->effects = 0;
	if( !pev->health )
		pev->health = GetSkillValue( "panthereye_health" );
	m_flFieldOfView = 0.5f;
	m_MonsterState = MONSTERSTATE_NONE;
	m_afCapability = bits_CAP_SQUAD;

	MonsterInit();
}

BOOL CPantherEye::CheckMeleeAttack1( float flDot, float flDist )
{
	return HasConditions( bits_COND_SEE_ENEMY ) && m_hEnemy != NULL && flDist <= PANTHEREYE_MELEE_DISTANCE && flDot >= 0.7f;
}

BOOL CPantherEye::CheckRangeAttack1( float flDot, float flDist )
{
	return FBitSet( pev->flags, FL_ONGROUND ) && flDist > 80.0f && flDist <= 256.0f && flDot >= 0.65f && gpGlobals->time >= m_flNextLeapTime;
}

void CPantherEye::Strike( float roll, float toRight, float forward, float up )
{
	CBaseEntity *pHurt = CheckTraceHullAttack( PANTHEREYE_MELEE_DISTANCE, (int)GetSkillValue( "panthereye_dmg_claw" ), DMG_SLASH );
	if( pHurt )
	{
		if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
		{
			pHurt->pev->punchangle.x = 5.0f;
			pHurt->pev->punchangle.z = roll;
			pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_right * toRight + gpGlobals->v_forward * forward + gpGlobals->v_up * up );
		}
		EmitSoundScript( "PantherEye.AttackHit" );
	}
	else EmitSoundScript( "PantherEye.AttackMiss" );

	if( RANDOM_LONG( 0, 1 ))
		EmitSoundScript( "PantherEye.Attack" );
}

void CPantherEye::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case PANTHEREYE_AE_STRIKE_LEFT:
		Strike( 18.0f, 100.0f, -50.0f, 50.0f );
		break;
	case PANTHEREYE_AE_STRIKE_RIGHT_LOW:
		Strike( -9.0f, -25.0f, -25.0f, 25.0f );
		break;
	case PANTHEREYE_AE_STRIKE_RIGHT_HIGH:
		Strike( -18.0f, -100.0f, -50.0f, 50.0f );
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

// Jumps so high that the arc ends about where the enemy is
void CPantherEye::Leap( void )
{
	if( m_hEnemy == NULL )
		return;

	ClearBits( pev->flags, FL_ONGROUND );
	SetAbsOrigin( GetAbsOrigin() + Vector( 0.0f, 0.0f, 1.0f ));	// off the ground, or it wouldn't fly

	const float gravity = Q_max( CVAR_GET_FLOAT( "sv_gravity" ), 1.0f );
	const Vector target = m_hEnemy->GetAbsOrigin() + m_hEnemy->pev->view_ofs;
	const float height = bound( 16.0f, target.z - GetAbsOrigin().z, EntityTemplates_LeapHeight( this, PANTHEREYE_LEAP_HEIGHT ));
	const float rise = sqrt( 2.0f * gravity * height );

	Vector velocity = ( target - GetAbsOrigin( )) * ( gravity / rise );
	velocity.z = rise;
	const float speed = velocity.Length();
	const float maxSpeed = EntityTemplates_LeapSpeed( this, PANTHEREYE_LEAP_SPEED );
	if( speed > maxSpeed )
		velocity = velocity * ( maxSpeed / speed );
	SetAbsVelocity( velocity );

	m_flNextLeapTime = gpGlobals->time + PANTHEREYE_LEAP_DELAY;
	EmitSoundScript( "PantherEye.LeapAttack" );
}

void CPantherEye::LeapTouch( CBaseEntity *pOther )
{
	if( !pOther->pev->takedamage || pOther->Classify() == Classify( ))
		return;

	if( !FBitSet( pev->flags, FL_ONGROUND ))
	{
		EmitSoundScript( "PantherEye.AttackHit" );
		pOther->TakeDamage( pev, pev, EntityTemplates_LeapDamage( this, GetSkillValue( "panthereye_dmg_claw" )), DMG_SLASH );
		if( pOther->IsPlayer( ))
		{
			pOther->pev->punchangle.x = 5.0f;
			pOther->pev->punchangle.z = RANDOM_LONG( 0, 1 ) ? 15.0f : -15.0f;
		}
		EntityTemplates_LeapPunch( this, pOther );
	}

	// the engine overwrites the velocity after a touch, so it is slowed down in the next think
	m_fLeapHit = true;
	SetTouch( NULL );
}

void CPantherEye::StartTask( Task_t *pTask )
{
	m_fLeaping = m_fLeapHit = false;
	SetTouch( NULL );
	BaseClass::StartTask( pTask );
}

void CPantherEye::RunTask( Task_t *pTask )
{
	if( m_fLeapHit )
	{
		// or it sails on over the head of its prey
		m_fLeapHit = false;
		Vector velocity = GetAbsVelocity();
		velocity.x *= 0.25f;
		velocity.y *= 0.25f;
		SetAbsVelocity( velocity );
	}

	if( pTask->iTask == TASK_RANGE_ATTACK1 )
	{
		if( !m_fSequenceFinished && !m_fLeaping && pev->frame >= PANTHEREYE_LEAP_FRAME )
		{
			m_fLeaping = true;
			SetTouch( &CPantherEye::LeapTouch );
			Leap();
		}
		else if( m_fSequenceFinished )
		{
			SetTouch( NULL );
		}
	}
	BaseClass::RunTask( pTask );
}

Schedule_t *CPantherEye::GetSchedule( void )
{
	if( HearsDanger( ))
		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
	return BaseClass::GetSchedule();
}

Schedule_t *CPantherEye::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_CHASE_ENEMY_FAILED:
		// can't walk there, but may be able to jump
		if( FBitSet( pev->flags, FL_ONGROUND ) && m_hEnemy != NULL && gpGlobals->time >= m_flNextLeapTime && HasConditions( bits_COND_SEE_ENEMY )
			&& ( m_hEnemy->GetAbsOrigin() - GetAbsOrigin( )).Length2D() < PANTHEREYE_LEAP_SPEED * 0.5f )
			return slPantherRangeAttack1;
		break;
	case SCHED_RANGE_ATTACK1:
		return slPantherRangeAttack1;
	}
	return BaseClass::GetScheduleOfType( Type );
}
