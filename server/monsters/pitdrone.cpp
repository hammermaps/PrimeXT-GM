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
// pit drone - predator of Race X that shoots its spikes
//=========================================================
#include "pitdrone.h"
#include "entities/pitdrone_spike.h"
#include "entity_sounds.h"
#include "game.h"
#include "scripted_sequence.h"
#include "skill_values.h"
#include "soundent.h"
#include "visuals.h"

enum
{
	SCHED_PDRONE_HURTHOP = LAST_COMMON_SCHEDULE + 1,
	SCHED_PDRONE_EAT,
	SCHED_PDRONE_SNIFF_AND_EAT,
	SCHED_PDRONE_COVER_AND_RELOAD,
};

enum
{
	TASK_PDRONE_HOPTURN = LAST_COMMON_TASK + 1,
};

enum
{
	PITDRONE_AE_SPIT = 1,
	PITDRONE_AE_BOTH_SLASH = 2,
	PITDRONE_AE_SINGLE_SLASH = 4,	// right claw first, then the left one
	PITDRONE_AE_HOP = 5,
	PITDRONE_AE_THROW = 6,
	PITDRONE_AE_RELOAD = 7,
};

constexpr int SPIKE_GROUP = 1;
constexpr int MAX_SPIKES = 6;
constexpr float SPRINT_DISTANCE = 255.0f;
constexpr float MELEE_DISTANCE = 70.0f;

LINK_ENTITY_TO_CLASS( monster_pitdrone, CPitdrone );

BEGIN_DATADESC( CPitdrone )
	DEFINE_KEYFIELD( m_iInitialAmmo, FIELD_INTEGER, "initammo" ),
	DEFINE_FIELD( m_flLastHurtTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextSpitTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextHopTime, FIELD_TIME ),
	DEFINE_FIELD( m_fLeftClaw, FIELD_BOOLEAN ),
END_DATADESC()

static const sound_script_default_t SOUND_IDLE = { "PitDrone.Idle", CHAN_VOICE,
	{ "pitdrone/pit_drone_idle1.wav", "pitdrone/pit_drone_idle2.wav", "pitdrone/pit_drone_idle3.wav" }, PITCH_NORM, 1.0f, 1.5f };
static const sound_script_default_t SOUND_ALERT = { "PitDrone.Alert", CHAN_VOICE,
	{ "pitdrone/pit_drone_alert1.wav", "pitdrone/pit_drone_alert2.wav", "pitdrone/pit_drone_alert3.wav" }, { 140, 160 } };
static const sound_script_default_t SOUND_PAIN = { "PitDrone.Pain", CHAN_VOICE,
	{ "pitdrone/pit_drone_pain1.wav", "pitdrone/pit_drone_pain2.wav", "pitdrone/pit_drone_pain3.wav", "pitdrone/pit_drone_pain4.wav" }, { 85, 120 } };
static const sound_script_default_t SOUND_DIE = { "PitDrone.Die", CHAN_VOICE,
	{ "pitdrone/pit_drone_die1.wav", "pitdrone/pit_drone_die2.wav", "pitdrone/pit_drone_die3.wav" } };
static const sound_script_default_t SOUND_ATTACK_HIT = { "PitDrone.AttackHit", CHAN_WEAPON,
	{ "bullchicken/bc_bite2.wav", "bullchicken/bc_bite3.wav" }, { 110, 120 }, 0.7f };

static const visual_default_t VISUAL_SPIT = visual_default_t( "Pitdrone.TinySpit" ).Model( "sprites/tinyspit.spr" )
	.RenderMode( kRenderTransAlpha ).Alpha( 255 );

static Task_t tlPDroneRangeAttack1[] =
{
	{ TASK_STOP_MOVING,	0.0f },
	{ TASK_FACE_IDEAL,	0.0f },
	{ TASK_RANGE_ATTACK1,	0.0f },
	{ TASK_SET_ACTIVITY,	(float)ACT_IDLE },
};

static Schedule_t slPDroneRangeAttack1[] =
{
	{
		tlPDroneRangeAttack1,
		ARRAYSIZE( tlPDroneRangeAttack1 ),
		bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE | bits_COND_ENEMY_OCCLUDED | bits_COND_NO_AMMO_LOADED,
		0,
		"PDrone Range Attack1"
	},
};

static Task_t tlPDroneChaseEnemy[] =
{
	{ TASK_SET_FAIL_SCHEDULE,	(float)SCHED_CHASE_ENEMY_FAILED },
	{ TASK_GET_PATH_TO_ENEMY,	0.0f },
	{ TASK_RUN_PATH,		0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,	0.0f },
};

static Schedule_t slPDroneChaseEnemy[] =
{
	{
		tlPDroneChaseEnemy,
		ARRAYSIZE( tlPDroneChaseEnemy ),
		bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_SMELL_FOOD | bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK1 | bits_COND_CAN_MELEE_ATTACK2 | bits_COND_TASK_FAILED | bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER | bits_SOUND_MEAT,
		"PDrone Chase Enemy"
	},
};

static Task_t tlPDroneHurtHop[] =
{
	{ TASK_STOP_MOVING,	0.0f },
	{ TASK_SOUND_WAKE,	0.0f },
	{ TASK_PDRONE_HOPTURN,	0.0f },
	{ TASK_FACE_ENEMY,	0.0f },	// in case it didn't turn all the way in the air
};

static Schedule_t slPDroneHurtHop[] =
{
	{ tlPDroneHurtHop, ARRAYSIZE( tlPDroneHurtHop ), 0, 0, "PDroneHurtHop" },
};

static Task_t tlPDroneEat[] =
{
	{ TASK_STOP_MOVING,			0.0f },
	{ TASK_EAT,				10.0f },	// in case it can't get to the food
	{ TASK_STORE_LASTPOSITION,		0.0f },
	{ TASK_GET_PATH_TO_BESTSCENT,		0.0f },
	{ TASK_WALK_PATH,			0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,		0.0f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_EAT,				50.0f },
	{ TASK_GET_PATH_TO_LASTPOSITION,	0.0f },
	{ TASK_WALK_PATH,			0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,		0.0f },
	{ TASK_CLEAR_LASTPOSITION,		0.0f },
};

static Schedule_t slPDroneEat[] =
{
	{
		tlPDroneEat,
		ARRAYSIZE( tlPDroneEat ),
		bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE | bits_COND_NEW_ENEMY,
		bits_SOUND_MEAT | bits_SOUND_CARCASS,	// don't break the schedule, but have to be noticed
		"PDroneEat"
	},
};

// the food is far away or hidden
static Task_t tlPDroneSniffAndEat[] =
{
	{ TASK_STOP_MOVING,			0.0f },
	{ TASK_EAT,				10.0f },
	{ TASK_STORE_LASTPOSITION,		0.0f },
	{ TASK_GET_PATH_TO_BESTSCENT,		0.0f },
	{ TASK_RUN_PATH,			0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,		0.0f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.5f },
	{ TASK_EAT,				50.0f },
	{ TASK_GET_PATH_TO_LASTPOSITION,	0.0f },
	{ TASK_WALK_PATH,			0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,		0.0f },
	{ TASK_CLEAR_LASTPOSITION,		0.0f },
};

static Schedule_t slPDroneSniffAndEat[] =
{
	{
		tlPDroneSniffAndEat,
		ARRAYSIZE( tlPDroneSniffAndEat ),
		bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE | bits_COND_NEW_ENEMY,
		bits_SOUND_MEAT | bits_SOUND_CARCASS,
		"PDroneSniffAndEat"
	},
};

static Task_t tlPDroneHideReload[] =
{
	{ TASK_STOP_MOVING,		0.0f },
	{ TASK_SET_FAIL_SCHEDULE,	(float)SCHED_RELOAD },
	{ TASK_FIND_COVER_FROM_ENEMY,	0.0f },
	{ TASK_RUN_PATH,		0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,	0.0f },
	{ TASK_REMEMBER,		(float)bits_MEMORY_INCOVER },
	{ TASK_FACE_ENEMY,		0.0f },
	{ TASK_PLAY_SEQUENCE,		(float)ACT_RELOAD },
};

static Schedule_t slPDroneHideReload[] =
{
	{
		tlPDroneHideReload,
		ARRAYSIZE( tlPDroneHideReload ),
		bits_COND_HEAVY_DAMAGE | bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"PDroneHideReload"
	},
};

static Task_t tlPDroneVictoryDance[] =
{
	{ TASK_STOP_MOVING,			0.0f },
	{ TASK_EAT,				10.0f },
	{ TASK_FACE_ENEMY,			0.0f },
	{ TASK_WAIT,				0.2f },
	{ TASK_STORE_LASTPOSITION,		0.0f },
	{ TASK_GET_PATH_TO_ENEMY_CORPSE,	40.0f },
	{ TASK_WALK_PATH,			0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,		0.0f },
	{ TASK_FACE_ENEMY,			0.0f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f },
	{ TASK_EAT,				50.0f },
	{ TASK_GET_PATH_TO_LASTPOSITION,	0.0f },
	{ TASK_WALK_PATH,			0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,		0.0f },
	{ TASK_CLEAR_LASTPOSITION,		0.0f },
};

static Schedule_t slPDroneVictoryDance[] =
{
	{
		tlPDroneVictoryDance,
		ARRAYSIZE( tlPDroneVictoryDance ),
		bits_COND_NEW_ENEMY | bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE,
		0,
		"PDroneVictoryDance"
	},
};

DEFINE_CUSTOM_SCHEDULES( CPitdrone )
{
	slPDroneRangeAttack1,
	slPDroneChaseEnemy,
	slPDroneHurtHop,
	slPDroneEat,
	slPDroneSniffAndEat,
	slPDroneHideReload,
	slPDroneVictoryDance,
};

IMPLEMENT_CUSTOM_SCHEDULES( CPitdrone, CBaseMonster );

int CPitdrone::Classify( void )
{
	return m_iClass ? m_iClass : CLASS_RACEX_PREDATOR;
}

int CPitdrone::ISoundMask( void )
{
	return bits_SOUND_WORLD | bits_SOUND_COMBAT | bits_SOUND_CARCASS | bits_SOUND_MEAT | bits_SOUND_GARBAGE | bits_SOUND_PLAYER;
}

const char *CPitdrone::OwnGibs( int &count )
{
	count = 5;
	return "models/pit_drone_gibs.mdl";
}

void CPitdrone::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "initammo" ))
	{
		m_iInitialAmmo = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else BaseClass::KeyValue( pkvd );
}

void CPitdrone::Precache( void )
{
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : "models/pit_drone.mdl" );
	PRECACHE_MODEL( "models/pit_drone_gibs.mdl" );
	PrecacheVisual( VISUAL_SPIT );
	UTIL_PrecacheOther( "pitdronespike" );

	for( const sound_script_default_t *sound : { &SOUND_IDLE, &SOUND_ALERT, &SOUND_PAIN, &SOUND_DIE, &SOUND_ATTACK_HIT } )
		PrecacheSoundScript( *sound );
	PrecacheSoundScript( "PitDrone.AttackMiss", SOUND_NPC_ATTACK_MISS );

	// played by the model
	PRECACHE_SOUND( "pitdrone/pit_drone_melee_attack1.wav" );
	PRECACHE_SOUND( "pitdrone/pit_drone_melee_attack2.wav" );
	PRECACHE_SOUND( "pitdrone/pit_drone_attack_spike1.wav" );
	PRECACHE_SOUND( "pitdrone/pit_drone_eat.wav" );
	PRECACHE_SOUND( "pitdrone/pit_drone_hunt3.wav" );
}

void CPitdrone::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/pit_drone.mdl" );
	UTIL_SetSize( pev, Vector( -16.0f, -16.0f, 0.0f ), Vector( 16.0f, 16.0f, 48.0f ));

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	pev->effects = 0;
	if( !pev->health )
		pev->health = GetSkillValue( "pitdrone_health" );
	m_flFieldOfView = 0.2f;
	m_MonsterState = MONSTERSTATE_NONE;
	m_flNextSpitTime = gpGlobals->time;

	// In Opposing Force the ones of a monstermaker had no spikes, because the key is missing there.
	if( m_iInitialAmmo >= 0 )
		m_cAmmoLoaded = m_iInitialAmmo ? Q_min( m_iInitialAmmo, MAX_SPIKES ) : MAX_SPIKES;
	else
		m_cAmmoLoaded = 0;
	ShowSpikes();

	MonsterInit();
}

// The bodies of the model go from none over all six down to one.
void CPitdrone::ShowSpikes( void )
{
	SetBodygroup( SPIKE_GROUP, m_cAmmoLoaded <= 0 ? 0 : MAX_SPIKES + 1 - Q_min( m_cAmmoLoaded, MAX_SPIKES ));
}

void CPitdrone::CheckAmmo( void )
{
	if( m_cAmmoLoaded <= 0 && m_iInitialAmmo >= 0 )
		SetConditions( bits_COND_NO_AMMO_LOADED );
}

void CPitdrone::IdleSound( void ) { EmitSoundScript( SOUND_IDLE.name ); }
void CPitdrone::AlertSound( void ) { EmitSoundScript( SOUND_ALERT.name ); }
void CPitdrone::PainSound( void ) { EmitSoundScript( SOUND_PAIN.name ); }
void CPitdrone::DeathSound( void ) { EmitSoundScript( SOUND_DIE.name ); }

int CPitdrone::IgnoreConditions( void )
{
	int ignore = BaseClass::IgnoreConditions();
	if( gpGlobals->time - m_flLastHurtTime <= 20.0f )
		ignore |= bits_COND_SMELL | bits_COND_SMELL_FOOD;
	return ignore;
}

int CPitdrone::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	// swerves if the enemy hits it on the way
	if( m_hEnemy != NULL && IsMoving() && pevAttacker == m_hEnemy->pev && gpGlobals->time - m_flLastHurtTime > 3.0f
		&& ( GetAbsOrigin() - m_hEnemy->GetAbsOrigin( )).Length2D() > SPRINT_DISTANCE )
	{
		const Vector goal = m_Route[m_iRouteIndex].vecLocation;
		Vector apex;
		if( FTriangulate( GetAbsOrigin(), goal, ( GetAbsOrigin() - goal ).Length2D() * 0.5f, m_hEnemy, &apex ))
			InsertWaypoint( apex, bits_MF_TO_DETOUR | bits_MF_DONT_SIMPLIFY );
	}
	m_flLastHurtTime = gpGlobals->time;
	return BaseClass::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

// both claws at once, less often than one after the other
BOOL CPitdrone::CheckMeleeAttack1( float flDot, float flDist )
{
	return RANDOM_LONG( 0, 2 ) == 0 && BaseClass::CheckMeleeAttack1( flDot, flDist );
}

BOOL CPitdrone::CheckRangeAttack1( float flDot, float flDist )
{
	if( m_cAmmoLoaded <= 0 || flDist <= 64.0f || flDist > 784.0f || flDot < 0.5f || gpGlobals->time < m_flNextSpitTime )
		return FALSE;
	if( IsMoving() && flDist >= 512.0f )
		return FALSE;	// would fall too far behind

	m_flNextSpitTime = gpGlobals->time + ( IsMoving() ? 5.0f : 0.5f );
	return TRUE;
}

void CPitdrone::ShootSpike( void )
{
	if( m_cAmmoLoaded > 0 )	// scripts can play the attack at any time
		m_cAmmoLoaded--;
	ShowSpikes();

	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector origin = GetAbsOrigin() + gpGlobals->v_forward * 15.0f + gpGlobals->v_up * 36.0f;
	Vector direction = gpGlobals->v_forward;
	if( CBaseEntity *pTarget = ScriptAttackTarget( ))
		direction = ( pTarget->Center() - origin ).Normalize();
	else if( !InScriptedAction( ))
		direction = (( m_hEnemy != NULL ? m_hEnemy->BodyTarget( GetAbsOrigin( )) : m_vecEnemyLKP ) - origin ).Normalize();
	direction.x += RANDOM_FLOAT( -0.01f, 0.01f );
	direction.y += RANDOM_FLOAT( -0.01f, 0.01f );
	direction.z += RANDOM_FLOAT( -0.01f, 0.0f );

	CPitdroneSpike::Shoot( this, origin, UTIL_VecToAngles( direction ), direction * CPitdroneSpike::SPEED );
	SendVisualSpray( origin, direction, GetVisual( VISUAL_SPIT ), 15, 210, 25 );
}

void CPitdrone::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case PITDRONE_AE_SPIT:
		ShootSpike();
		break;

	case PITDRONE_AE_BOTH_SLASH:
		if( CBaseEntity *pHurt = CheckTraceHullAttack( MELEE_DISTANCE, GetSkillValue( "pitdrone_dmg_bite" ), DMG_SLASH ))
		{
			if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
				pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_forward * 100.0f + gpGlobals->v_up * 100.0f );
		}
		break;

	case PITDRONE_AE_SINGLE_SLASH:
		{
			CBaseEntity *pHurt = CheckTraceHullAttack( MELEE_DISTANCE, GetSkillValue( "pitdrone_dmg_whip" ), DMG_SLASH );
			const float side = m_fLeftClaw ? 1.0f : -1.0f;
			if( !pHurt )
				EmitSoundScript( "PitDrone.AttackMiss" );
			else if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
			{
				pHurt->pev->punchangle = Vector( 20.0f, 0.0f, 20.0f * side );
				pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_right * ( 100.0f * side ) + gpGlobals->v_forward * 100.0f );
			}
			m_fLeftClaw = !m_fLeftClaw;
		}
		break;

	case PITDRONE_AE_RELOAD:
		m_cAmmoLoaded = m_iInitialAmmo >= 0 ? MAX_SPIKES : 0;
		ShowSpikes();
		ClearConditions( bits_COND_NO_AMMO_LOADED );
		break;

	case PITDRONE_AE_HOP:
		ClearBits( pev->flags, FL_ONGROUND );
		SetAbsVelocity( GetAbsVelocity() + Vector( 0.0f, 0.0f, 0.3125f * g_psv_gravity->value ));
		break;

	case PITDRONE_AE_THROW:
		if( CBaseEntity *pHurt = CheckTraceHullAttack( MELEE_DISTANCE, 0, 0 ))
		{
			EmitSoundScript( SOUND_ATTACK_HIT.name );
			UTIL_ScreenShake( pHurt->GetAbsOrigin(), 25.0f, 1.5f, 0.7f, 2.0f );
			if( pHurt->IsPlayer( ))
				pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_forward * 200.0f + gpGlobals->v_up * 200.0f );
		}
		break;

	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

void CPitdrone::RunAI( void )
{
	BaseClass::RunAI();
	if( m_hEnemy != NULL && m_Activity == ACT_RUN && ( GetAbsOrigin() - m_hEnemy->GetAbsOrigin( )).Length2D() < SPRINT_DISTANCE )
		pev->framerate = 1.25f;	// sprint for the last bit
}

Schedule_t *CPitdrone::GetSchedule( void )
{
	if( HearsDanger( ))
		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );

	switch( m_MonsterState )
	{
	case MONSTERSTATE_ALERT:
	case MONSTERSTATE_HUNT:
		if( HasConditions( bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE ) && gpGlobals->time >= m_flNextHopTime )
			return GetScheduleOfType( SCHED_PDRONE_HURTHOP );
		if( HasConditions( bits_COND_ENEMY_DEAD ) && pev->health < pev->max_health )
			return GetScheduleOfType( SCHED_VICTORY_DANCE );
		if( HasConditions( bits_COND_SMELL_FOOD ))
		{
			CSound *pSound = PBestScent();
			const bool hidden = pSound && ( !FInViewCone( &pSound->m_vecOrigin ) || !FVisible( pSound->m_vecOrigin ));
			return GetScheduleOfType( hidden ? SCHED_PDRONE_SNIFF_AND_EAT : SCHED_PDRONE_EAT );
		}
		break;

	case MONSTERSTATE_COMBAT:
		if( HasConditions( bits_COND_ENEMY_DEAD ))
			break;	// the base class cares for dead enemies
		if( HasConditions( bits_COND_NEW_ENEMY ))
			return GetScheduleOfType( SCHED_WAKE_ANGRY );
		if( HasConditions( bits_COND_NO_AMMO_LOADED ) && m_iInitialAmmo >= 0 )
			return GetScheduleOfType( SCHED_PDRONE_COVER_AND_RELOAD );
		if( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ))
			return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
		if( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
			return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
		if( HasConditions( bits_COND_CAN_MELEE_ATTACK2 ))
			return GetScheduleOfType( SCHED_MELEE_ATTACK2 );
		return GetScheduleOfType( SCHED_CHASE_ENEMY );

	default:
		break;
	}
	return BaseClass::GetSchedule();
}

Schedule_t *CPitdrone::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_RANGE_ATTACK1:
		return slPDroneRangeAttack1;
	case SCHED_CHASE_ENEMY:
		return slPDroneChaseEnemy;
	case SCHED_VICTORY_DANCE:
		return slPDroneVictoryDance;
	case SCHED_PDRONE_HURTHOP:
		return slPDroneHurtHop;
	case SCHED_PDRONE_EAT:
		return slPDroneEat;
	case SCHED_PDRONE_SNIFF_AND_EAT:
		return slPDroneSniffAndEat;
	case SCHED_PDRONE_COVER_AND_RELOAD:
		return slPDroneHideReload;
	case SCHED_CHASE_ENEMY_FAILED:
		m_flNextSpitTime = gpGlobals->time;	// can't get closer
		break;
	}
	return BaseClass::GetScheduleOfType( Type );
}

void CPitdrone::StartTask( Task_t *pTask )
{
	if( pTask->iTask != TASK_PDRONE_HOPTURN )
	{
		BaseClass::StartTask( pTask );
		return;
	}
	m_iTaskStatus = TASKSTATUS_RUNNING;
	m_flNextHopTime = gpGlobals->time + 5.0f;
	SetActivity( ACT_HOP );
	MakeIdealYaw( m_vecEnemyLKP );
}

void CPitdrone::RunTask( Task_t *pTask )
{
	if( pTask->iTask != TASK_PDRONE_HOPTURN )
	{
		BaseClass::RunTask( pTask );
		return;
	}
	MakeIdealYaw( m_vecEnemyLKP );
	ChangeYaw( pev->yaw_speed );
	if( m_fSequenceFinished )
		TaskComplete();
}
