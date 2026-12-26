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
//=========================================================
// gonome - a zombie whose headcrab has grown for a long time
//=========================================================
#include "gonome.h"
#include "entities/gonome_guts.h"
#include "player.h"
#include "entity_sounds.h"
#include "scripted_sequence.h"
#include "skill_values.h"
#include "animation.h"

enum
{
	GONOME_AE_SLASH_RIGHT = 1,
	GONOME_AE_SLASH_LEFT = 2,
	GONOME_AE_SPIT = 3,		// has the guts in the hand
	GONOME_AE_THROW = 4,
	GONOME_AE_BITE1 = 19,
	GONOME_AE_BITE2,
	GONOME_AE_BITE3,
	GONOME_AE_BITE4,
};

constexpr float MELEE_DISTANCE = 70.0f;
constexpr float BITE_DISTANCE = 48.0f;
constexpr float FLINCH_DELAY = 2.0f;

LINK_ENTITY_TO_CLASS( monster_gonome, CGonome );

BEGIN_DATADESC( CGonome )
	DEFINE_FIELD( m_flNextFlinch, FIELD_TIME ),
	DEFINE_FIELD( m_flNextThrowTime, FIELD_TIME ),
	DEFINE_FIELD( m_hGuts, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hLockedPlayer, FIELD_EHANDLE ),
	DEFINE_FIELD( m_fBiting, FIELD_BOOLEAN ),
END_DATADESC()

static const sound_script_default_t SOUND_IDLE = { "Gonome.Idle", CHAN_VOICE,
	{ "gonome/gonome_idle1.wav", "gonome/gonome_idle2.wav", "gonome/gonome_idle3.wav" }, { 95, 105 } };
static const sound_script_default_t SOUND_ALERT = { "Gonome.Alert", CHAN_VOICE,
	{ "zombie/zo_alert10.wav", "zombie/zo_alert20.wav", "zombie/zo_alert30.wav" }, { 95, 104 } };
static const sound_script_default_t SOUND_PAIN = { "Gonome.Pain", CHAN_VOICE,
	{ "gonome/gonome_pain1.wav", "gonome/gonome_pain2.wav", "gonome/gonome_pain3.wav", "gonome/gonome_pain4.wav" }, { 95, 104 } };
static const sound_script_default_t SOUND_DIE = { "Gonome.Die", CHAN_VOICE,
	{ "gonome/gonome_death2.wav", "gonome/gonome_death3.wav", "gonome/gonome_death4.wav" } };
static const sound_script_default_t SOUND_BITE = { "Gonome.Bite", CHAN_WEAPON,
	{ "bullchicken/bc_bite2.wav", "bullchicken/bc_bite3.wav" }, { 90, 110 } };
static const sound_script_default_t SOUND_MELEE1 = { "Gonome.Melee1", CHAN_BODY, { "gonome/gonome_melee1.wav" } };
static const sound_script_default_t SOUND_MELEE2 = { "Gonome.Melee2", CHAN_BODY, { "gonome/gonome_melee2.wav" } };

static Task_t tlGonomeRangeAttack1[] =
{
	{ TASK_STOP_MOVING,	0.0f },
	{ TASK_FACE_IDEAL,	0.0f },
	{ TASK_RANGE_ATTACK1,	0.0f },
	{ TASK_SET_ACTIVITY,	(float)ACT_IDLE },
};

static Schedule_t slGonomeRangeAttack1[] =
{
	{
		tlGonomeRangeAttack1,
		ARRAYSIZE( tlGonomeRangeAttack1 ),
		bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE | bits_COND_ENEMY_OCCLUDED | bits_COND_NO_AMMO_LOADED,
		0,
		"Gonome Range Attack1"
	},
};

static Task_t tlGonomeChaseEnemy[] =
{
	{ TASK_SET_FAIL_SCHEDULE,	(float)SCHED_CHASE_ENEMY_FAILED },
	{ TASK_GET_PATH_TO_ENEMY,	0.0f },
	{ TASK_RUN_PATH,		0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,	0.0f },
};

static Schedule_t slGonomeChaseEnemy[] =
{
	{
		tlGonomeChaseEnemy,
		ARRAYSIZE( tlGonomeChaseEnemy ),
		bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_SMELL_FOOD | bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK1 | bits_COND_CAN_MELEE_ATTACK2 | bits_COND_TASK_FAILED,
		0,
		"Gonome Chase Enemy"
	},
};

// eats the body
static Task_t tlGonomeVictoryDance[] =
{
	{ TASK_STOP_MOVING,			0.0f },
	{ TASK_WAIT,				0.1f },
	{ TASK_GET_PATH_TO_ENEMY_CORPSE,	40.0f },
	{ TASK_WALK_PATH,			0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,		0.0f },
	{ TASK_FACE_ENEMY,			0.0f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_VICTORY_DANCE },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_VICTORY_DANCE },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_VICTORY_DANCE },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
};

static Schedule_t slGonomeVictoryDance[] =
{
	{
		tlGonomeVictoryDance,
		ARRAYSIZE( tlGonomeVictoryDance ),
		bits_COND_NEW_ENEMY | bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE,
		0,
		"GonomeVictoryDance"
	},
};

DEFINE_CUSTOM_SCHEDULES( CGonome )
{
	slGonomeRangeAttack1,
	slGonomeChaseEnemy,
	slGonomeVictoryDance,
};

IMPLEMENT_CUSTOM_SCHEDULES( CGonome, CBaseMonster );

int CGonome::Classify( void )
{
	return m_iClass ? m_iClass : CLASS_ALIEN_MONSTER;
}

void CGonome::Precache( void )
{
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : "models/gonome.mdl" );
	UTIL_PrecacheOther( "gonomeguts" );

	for( const sound_script_default_t *sound : { &SOUND_IDLE, &SOUND_ALERT, &SOUND_PAIN, &SOUND_DIE, &SOUND_BITE, &SOUND_MELEE1, &SOUND_MELEE2 } )
		PrecacheSoundScript( *sound );
	PrecacheSoundScript( "Gonome.AttackHit", SOUND_NPC_ATTACK_HIT );
	PrecacheSoundScript( "Gonome.AttackMiss", SOUND_NPC_ATTACK_MISS );

	// played by the model
	PRECACHE_SOUND( "zombie/claw_miss2.wav" );
	PRECACHE_SOUND( "gonome/gonome_run.wav" );
	PRECACHE_SOUND( "gonome/gonome_eat.wav" );
	PRECACHE_SOUND( "gonome/gonome_jumpattack.wav" );
}

void CGonome::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/gonome.mdl" );
	UTIL_SetSize( pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	pev->effects = 0;
	if( !pev->health )
		pev->health = GetSkillValue( "gonome_health" );
	m_flFieldOfView = 0.2f;
	m_MonsterState = MONSTERSTATE_NONE;
	m_afCapability = bits_CAP_DOORS_GROUP;
	m_flNextThrowTime = gpGlobals->time;

	MonsterInit();
}

void CGonome::IdleSound( void ) { EmitSoundScript( SOUND_IDLE.name ); }
void CGonome::AlertSound( void ) { EmitSoundScript( SOUND_ALERT.name ); }
void CGonome::DeathSound( void ) { EmitSoundScript( SOUND_DIE.name ); }

void CGonome::PainSound( void )
{
	if( RANDOM_LONG( 0, 2 ) == 0 )
		EmitSoundScript( SOUND_PAIN.name );
}

int CGonome::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( bitsDamageType == DMG_BULLET )
	{
		const Vector direction = ( GetAbsOrigin() - ( pevInflictor->absmin + pevInflictor->absmax ) * 0.5f ).Normalize();
		SetAbsVelocity( GetAbsVelocity() + direction * DamageForce( flDamage ));
	}
	return BaseClass::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CGonome::Killed( entvars_t *pevAttacker, int iGib )
{
	ClearGuts();
	UnlockPlayer();
	BaseClass::Killed( pevAttacker, iGib );
}

void CGonome::UpdateOnRemove( void )
{
	ClearGuts();
	UnlockPlayer();
	BaseClass::UpdateOnRemove();
}

CGonomeGuts *CGonome::Guts( const Vector &origin )
{
	if( m_hGuts == NULL )
		m_hGuts = CGonomeGuts::Create( this, origin );
	return static_cast<CGonomeGuts *>( (CBaseEntity *)m_hGuts );
}

void CGonome::ClearGuts( void )
{
	UTIL_Remove( m_hGuts );
	m_hGuts = NULL;
}

void CGonome::UnlockPlayer( void )
{
	CBaseEntity *pPlayer = m_hLockedPlayer;
	if( pPlayer && pPlayer->IsPlayer( ))
		static_cast<CBasePlayer *>( pPlayer )->EnableControl( TRUE );
	m_hLockedPlayer = NULL;
}

BOOL CGonome::CheckRangeAttack1( float flDot, float flDist )
{
	if( flDist < 256.0f || flDist > 784.0f || flDot < 0.5f || gpGlobals->time < m_flNextThrowTime )
		return FALSE;
	if( IsMoving() && flDist >= 512.0f )
		return FALSE;	// would fall too far behind
	if( m_hEnemy != NULL && fabs( GetAbsOrigin().z - m_hEnemy->GetAbsOrigin().z ) > 256.0f )
		return FALSE;

	m_flNextThrowTime = gpGlobals->time + ( IsMoving() ? 5.0f : 0.5f );
	return TRUE;
}

int CGonome::SequenceForActivity( Activity activity )
{
	const char *name = NULL;
	if( activity == ACT_MELEE_ATTACK1 && m_hEnemy != NULL )
	{
		m_fBiting = ( GetAbsOrigin() - m_hEnemy->GetAbsOrigin( )).Length2D() < BITE_DISTANCE;
		name = m_fBiting ? "attack2" : "attack1";
	}
	else if( activity == ACT_RUN && m_hEnemy != NULL )
	{
		name = ( GetAbsOrigin() - m_hEnemy->GetAbsOrigin( )).Length() <= 512.0f ? "runshort" : "runlong";
	}

	const int sequence = name ? LookupSequence( name ) : ACTIVITY_NOT_AVAILABLE;
	return sequence != ACTIVITY_NOT_AVAILABLE ? sequence : BaseClass::SequenceForActivity( activity );
}

void CGonome::SetActivity( Activity NewActivity )
{
	if( NewActivity != ACT_RANGE_ATTACK1 )
		ClearGuts();
	if( NewActivity != ACT_MELEE_ATTACK1 || m_hEnemy == NULL )
		UnlockPlayer();
	BaseClass::SetActivity( NewActivity );

	if( NewActivity == ACT_MELEE_ATTACK1 )
		EmitSoundScript( m_fBiting ? SOUND_MELEE2.name : SOUND_MELEE1.name );
}

int CGonome::IgnoreConditions( void )
{
	int ignore = BaseClass::IgnoreConditions();

	if( m_Activity == ACT_RANGE_ATTACK1 )
		ignore |= bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE | bits_COND_ENEMY_TOOFAR | bits_COND_ENEMY_OCCLUDED;
	else if( m_Activity == ACT_MELEE_ATTACK1 && m_flNextFlinch >= gpGlobals->time )
		ignore |= bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE;

	if(( m_Activity == ACT_SMALL_FLINCH || m_Activity == ACT_BIG_FLINCH ) && m_flNextFlinch < gpGlobals->time )
		m_flNextFlinch = gpGlobals->time + FLINCH_DELAY;
	return ignore;
}

void CGonome::Slash( float side )
{
	CBaseEntity *pHurt = CheckTraceHullAttack( MELEE_DISTANCE, GetSkillValue( "gonome_dmg_one_slash" ), DMG_SLASH );
	if( pHurt && FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
	{
		pHurt->pev->punchangle.x = 5.0f;
		pHurt->pev->punchangle.z = 9.0f * side;
		pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_right * ( 25.0f * side ));
	}
	EmitSoundScript( pHurt ? "Gonome.AttackHit" : "Gonome.AttackMiss" );
}

void CGonome::Bite( bool last )
{
	CBaseEntity *pHurt = CheckTraceHullAttack( MELEE_DISTANCE, GetSkillValue( "gonome_dmg_one_bite" ), DMG_SLASH );
	if( last )
		UnlockPlayer();
	if( !pHurt )
		return;

	EmitSoundScript( SOUND_BITE.name );
	if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
	{
		pHurt->pev->punchangle.x = last ? 15.0f : 9.0f;
		pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() - gpGlobals->v_forward * ( last ? 75.0f : 25.0f ));
	}
	if( !last && m_hLockedPlayer == NULL && pHurt->IsPlayer() && pHurt->IsAlive() && GetSkillValue( "gonome_lock_player" ))
	{
		static_cast<CBasePlayer *>( pHurt )->EnableControl( FALSE );
		m_hLockedPlayer = pHurt;
	}
}

void CGonome::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case GONOME_AE_SPIT:
	case GONOME_AE_THROW:
		{
			Vector origin, angles;
			GetAttachment( 0, origin, angles );
			CGonomeGuts *guts = Guts( origin );
			if( pEvent->event == GONOME_AE_SPIT )
			{
				guts->Hold( this );
			}
			else
			{
				UTIL_MakeVectors( GetAbsAngles( ));
				Vector direction = gpGlobals->v_forward;
				if( CBaseEntity *pTarget = ScriptAttackTarget( ))
					direction = ( pTarget->Center() - origin ).Normalize();
				else if( !InScriptedAction( ))
					direction = (( m_hEnemy != NULL ? m_hEnemy->BodyTarget( GetAbsOrigin( )) : m_vecEnemyLKP ) - origin ).Normalize();
				guts->Throw( origin, direction * CGonomeGuts::SPEED );
				m_hGuts = NULL;
			}
			UTIL_BloodDrips( origin, UTIL_RandomBloodVector(), BLOOD_COLOR_RED, 35 );
		}
		break;
	case GONOME_AE_SLASH_LEFT:
		Slash( 1.0f );
		break;
	case GONOME_AE_SLASH_RIGHT:
		Slash( -1.0f );
		break;
	case GONOME_AE_BITE1:
	case GONOME_AE_BITE2:
	case GONOME_AE_BITE3:
	case GONOME_AE_BITE4:
		Bite( pEvent->event == GONOME_AE_BITE4 );
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

Schedule_t *CGonome::GetSchedule( void )
{
	if( HearsDanger( ))
		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );

	if( m_MonsterState == MONSTERSTATE_COMBAT && !HasConditions( bits_COND_ENEMY_DEAD ))
	{
		if( HasConditions( bits_COND_NEW_ENEMY ))
			return GetScheduleOfType( SCHED_WAKE_ANGRY );
		if( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ))
			return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
		if( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
			return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
		return GetScheduleOfType( SCHED_CHASE_ENEMY );
	}
	return BaseClass::GetSchedule();
}

Schedule_t *CGonome::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_RANGE_ATTACK1:
		return slGonomeRangeAttack1;
	case SCHED_CHASE_ENEMY:
		return slGonomeChaseEnemy;
	case SCHED_VICTORY_DANCE:
		return slGonomeVictoryDance;
	case SCHED_CHASE_ENEMY_FAILED:
		m_flNextThrowTime = gpGlobals->time;	// can't get closer
		break;
	}
	return BaseClass::GetScheduleOfType( Type );
}
