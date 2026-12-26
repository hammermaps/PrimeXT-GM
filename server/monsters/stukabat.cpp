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

// Stukabat: a flying alien that spits poison from above, claws at close range and sleeps at the ceiling.
// Ported from halflife-featureful.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "animation.h"
#include "weapons.h"
#include "schedule.h"
#include "soundent.h"
#include "nodes.h"
#include "decals.h"
#include "entity_sounds.h"
#include "skill_values.h"

#define STUKABAT_AE_BOMB		1
#define STUKABAT_AE_CLAW		2
#define STUKABAT_AE_FLAPSOUND		9

#define STUKABAT_SPEED			370.0f
#define STUKABAT_BOMB_SPEED		900.0f

static const sound_script_default_t SOUND_ATTACK = { "Stukabat.Attack", CHAN_WEAPON,
	{ "bullchicken/bc_attack1.wav" } };
static const sound_script_default_t SOUND_ATTACK_HIT = { "Stukabat.AttackHit", CHAN_WEAPON,
	{ "headcrab/hc_headbite.wav" }, { 120, 140 }, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_ATTACK_MISS = { "Stukabat.AttackMiss", CHAN_WEAPON,
	{ "zombie/claw_miss2.wav" } };
static const sound_script_default_t SOUND_FLAP = { "Stukabat.Flap", CHAN_BODY,
	{ "zombie/claw_miss1.wav" } };
static const sound_script_default_t SOUND_BOMB_HIT = { "Stukabat.BombHit", CHAN_WEAPON,
	{ "bullchicken/bc_spithit1.wav", "bullchicken/bc_spithit2.wav" }, { 90, 110 } };

// without a voice of its own, a sound replacement file can give it one
static const sound_script_default_t SOUNDS_VOICE[] =
{
	{ "Stukabat.Idle", CHAN_VOICE, {} },
	{ "Stukabat.Alert", CHAN_VOICE, {} },
	{ "Stukabat.Pain", CHAN_VOICE, {} },
	{ "Stukabat.Die", CHAN_VOICE, {} },
};

//=========================================================
// the poison it spits
//=========================================================
class CStukaBomb : public CBaseEntity
{
	DECLARE_CLASS( CStukaBomb, CBaseEntity );
public:
	void Spawn( void ) override
	{
		Precache();
		pev->classname = MAKE_STRING( "stukabomb" );
		pev->movetype = MOVETYPE_TOSS;
		pev->solid = SOLID_BBOX;
		SET_MODEL( edict(), "models/spit.mdl" );
		UTIL_SetSize( pev, g_vecZero, g_vecZero );
	}

	void Precache( void ) override
	{
		PRECACHE_MODEL( "models/spit.mdl" );
		PrecacheSoundScript( SOUND_BOMB_HIT );
	}

	void Touch( CBaseEntity *pOther ) override;
};

LINK_ENTITY_TO_CLASS( stukabomb, CStukaBomb );

void CStukaBomb::Touch( CBaseEntity *pOther )
{
	EmitSoundScript( "Stukabat.BombHit" );

	if( !pOther->pev->takedamage )
	{
		TraceResult tr;
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + GetAbsVelocity() * 0.1f, dont_ignore_monsters, edict(), &tr );
		UTIL_DecalTrace( &tr, va( "{yblood%d", RANDOM_LONG( 2, 5 )));
	}

	entvars_t *pevOwner = !FNullEnt( pev->owner ) ? VARS( pev->owner ) : pev;
	::RadiusDamage( GetAbsOrigin(), pev, pevOwner, GetSkillValue( "stuka_dmg_bomb" ), 64.0f, CLASS_NONE, DMG_POISON );

	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( 0 );
}

//=========================================================
// the bat
//=========================================================
enum
{
	STUKABAT_MODE_FLYING = 0,
	STUKABAT_MODE_GOING_TO_PERCH,
	STUKABAT_MODE_ON_CEILING,
	STUKABAT_MODE_WAITING
};

enum
{
	SCHED_STUKA_REST_PERCH = LAST_COMMON_SCHEDULE + 1,
	SCHED_STUKA_FREEROAM_NO_WAIT,
};

enum
{
	TASK_STUKA_FIND_PERCH = LAST_COMMON_TASK + 1,
	TASK_STUKA_FIND_GROUND,
	TASK_STUKA_FALL
};

class CStukabat : public CBaseMonster
{
	DECLARE_CLASS( CStukabat, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_ALIEN_MONSTER; }
	void SetYawSpeed( void ) override { pev->yaw_speed = 150; }
	void SetActivity( Activity NewActivity ) override;
	int SequenceForActivity( Activity activity ) override;
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;

	BOOL CheckRangeAttack1( float flDot, float flDist ) override	// spit
	{
		return pev->movetype == MOVETYPE_FLY && m_flNextBomb <= gpGlobals->time && flDist > 96 && flDist <= 1024 && flDot > 0.6f;
	}
	BOOL CheckRangeAttack2( float flDot, float flDist ) override	// claw
	{
		return pev->movetype == MOVETYPE_FLY && flDist <= 64 && flDot >= 0.5f;
	}
	BOOL CheckMeleeAttack1( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckMeleeAttack2( float flDot, float flDist ) override { return FALSE; }

	Activity GetStoppedActivity( void ) override { return pev->movetype == MOVETYPE_FLY ? ACT_HOVER : ACT_CROUCHIDLE; }
	void Stop( void ) override;
	void MonsterThink( void ) override;
	void Move( float flInterval = 0.1 ) override;
	void MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval ) override;
	BOOL ShouldAdvanceRoute( float flWaypointDist ) override;
	int CheckLocalMove( const Vector &vecStart, const Vector &vecEnd, CBaseEntity *pTarget, float *pflDist ) override;

	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;

	void IdleSound( void ) override { EmitSoundScript( "Stukabat.Idle" ); }
	void AlertSound( void ) override { EmitSoundScript( "Stukabat.Alert" ); }
	void PainSound( void ) override { EmitSoundScript( "Stukabat.Pain" ); }
	void DeathSound( void ) override { EmitSoundScript( "Stukabat.Die" ); }

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	void SetActiveMode( int mode );
	void Claw( void );
	void Spit( void );
	float CeilingPos( const Vector &position, edict_t **ppHit );
	float FloorZ( const Vector &position );
	bool FindPerchPosition( Vector position, Vector &perch );
	bool FindPerchNode( float distance, Vector &perch );

	Vector	m_vecSaveVelocity;
	float	m_flStopTime;		// when it looks for a place to sleep
	int	m_iMode;
	float	m_flFlightSpeed;
	float	m_flNextBomb;
	bool	m_fDidClaw;
};

LINK_ENTITY_TO_CLASS( monster_stukabat, CStukabat );

BEGIN_DATADESC( CStukabat )
	DEFINE_FIELD( m_vecSaveVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( m_flStopTime, FIELD_TIME ),
	DEFINE_FIELD( m_iMode, FIELD_INTEGER ),
	DEFINE_FIELD( m_flFlightSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextBomb, FIELD_TIME ),
	DEFINE_FIELD( m_fDidClaw, FIELD_BOOLEAN ),
END_DATADESC()

static Task_t tlStukaRestPerch[] =
{
	{ TASK_SET_FAIL_SCHEDULE,	(float)SCHED_STUKA_FREEROAM_NO_WAIT },
	{ TASK_STOP_MOVING,		0			},
	{ TASK_STUKA_FIND_PERCH,	0			},
	{ TASK_RUN_PATH,		0			},
	{ TASK_WAIT_FOR_MOVEMENT,	0			},
	{ TASK_PLAY_SEQUENCE,		(float)ACT_STAND	},
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE		},
};

static Schedule_t slStukaRestPerch[] =
{
	{ tlStukaRestPerch, ARRAYSIZE( tlStukaRestPerch ),
	bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE | bits_COND_NEW_ENEMY, 0, "StukaRestPerch" },
};

static Task_t tlStukaDie[] =
{
	{ TASK_STOP_MOVING,	0 },
	{ TASK_SOUND_DIE,	0 },
	{ TASK_STUKA_FALL,	0 },
	{ TASK_DIE,		0 },
};

static Schedule_t slStukaDie[] =
{
	{ tlStukaDie, ARRAYSIZE( tlStukaDie ), 0, 0, "StukaDie" },
};

static Task_t tlStukaTakeOff[] =
{
	{ TASK_STOP_MOVING,	0			},
	{ TASK_PLAY_SEQUENCE,	(float)ACT_LEAP		},
	{ TASK_PLAY_SEQUENCE,	(float)ACT_HOVER	},
};

static Schedule_t slStukaTakeOff[] =
{
	{ tlStukaTakeOff, ARRAYSIZE( tlStukaTakeOff ), 0, 0, "StukaTakeOff" },
};

// from node to node, also the way off the ground and after a perch that was not found
static Task_t tlStukaFreeroam[] =
{
	{ TASK_STOP_MOVING,			0		},
	{ TASK_WAIT_RANDOM,			0.5f		},
	{ TASK_GET_PATH_TO_FREEROAM_NODE,	0		},
	{ TASK_WALK_PATH,			0		},
	{ TASK_WAIT_FOR_MOVEMENT,		0		},
	{ TASK_WAIT_PVS,			0		},
};

static Schedule_t slStukaFreeroam[] =
{
	{ tlStukaFreeroam, ARRAYSIZE( tlStukaFreeroam ),
	bits_COND_NEW_ENEMY | bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE | bits_COND_HEAR_SOUND,
	bits_SOUND_DANGER, "StukaFreeroam" },
};

static Task_t tlStukaTakeOffAndFly[] =
{
	{ TASK_STOP_MOVING,	0					},
	{ TASK_PLAY_SEQUENCE,	(float)ACT_LEAP				},
	{ TASK_PLAY_SEQUENCE,	(float)ACT_HOVER			},
	{ TASK_SET_SCHEDULE,	(float)SCHED_STUKA_FREEROAM_NO_WAIT	},
};

static Schedule_t slStukaTakeOffAndFly[] =
{
	{ tlStukaTakeOffAndFly, ARRAYSIZE( tlStukaTakeOffAndFly ), 0, 0, "StukaTakeOffAndFly" },
};

// lands beside the corpse of its enemy and eats
static Task_t tlStukaVictoryDance[] =
{
	{ TASK_STOP_MOVING,			0			},
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,	(float)ACT_HOVER	},
	{ TASK_STUKA_FIND_GROUND,		0			},
	{ TASK_WALK_PATH,			0			},
	{ TASK_WAIT_FOR_MOVEMENT,		0			},
	{ TASK_PLAY_SEQUENCE,			(float)ACT_LAND		},
	{ TASK_GET_PATH_TO_ENEMY_CORPSE,	0			},
	{ TASK_WALK_PATH,			0			},
	{ TASK_WAIT_FOR_MOVEMENT,		0			},
	{ TASK_PLAY_SEQUENCE,			(float)ACT_EAT		},
	{ TASK_GET_HEALTH_FROM_FOOD,		0.25f			},
};

static Schedule_t slStukaVictoryDance[] =
{
	{ tlStukaVictoryDance, ARRAYSIZE( tlStukaVictoryDance ),
	bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE | bits_COND_NEW_ENEMY | bits_COND_HEAR_SOUND,
	bits_SOUND_DANGER, "StukaVictoryDance" },
};

DEFINE_CUSTOM_SCHEDULES( CStukabat )
{
	slStukaRestPerch,
	slStukaTakeOff,
	slStukaTakeOffAndFly,
	slStukaFreeroam,
	slStukaVictoryDance,
	slStukaDie,
}; IMPLEMENT_CUSTOM_SCHEDULES( CStukabat, CBaseMonster );

void CStukabat::Spawn( void )
{
	Precache();

	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/stukabat.mdl" );
	UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 24 ));

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_FLY;
	SetBits( pev->flags, FL_FLY );
	m_bloodColor = BLOOD_COLOR_YELLOW;
	if( !pev->health )
		pev->health = GetSkillValue( "stuka_health" );
	pev->view_ofs = Vector( 0, 0, 22 );
	m_flFieldOfView = 0.5f;
	m_MonsterState = MONSTERSTATE_NONE;

	MonsterInit();
	SetActivity( ACT_FLY );
	SetActiveMode( STUKABAT_MODE_FLYING );
	m_flFlightSpeed = 0;
}

void CStukabat::Precache( void )
{
	PRECACHE_MODEL( pev->model ? (char *)STRING( pev->model ) : "models/stukabat.mdl" );
	UTIL_PrecacheOther( "stukabomb" );
	PrecacheSoundScript( SOUND_ATTACK );
	PrecacheSoundScript( SOUND_ATTACK_HIT );
	PrecacheSoundScript( SOUND_ATTACK_MISS );
	PrecacheSoundScript( SOUND_FLAP );
	for( const sound_script_default_t &sound : SOUNDS_VOICE )
		PrecacheSoundScript( sound );
}

// at the ceiling it sees all around, but not far
void CStukabat::SetActiveMode( int mode )
{
	if( mode == STUKABAT_MODE_FLYING )
		m_flStopTime = gpGlobals->time + 5.0f;

	m_iMode = mode;
	m_flFieldOfView = mode == STUKABAT_MODE_ON_CEILING ? VIEW_FIELD_FULL : 0.5f;
	m_flDistLook = mode == STUKABAT_MODE_ON_CEILING ? 256.0f : 2048.0f;
}

void CStukabat::Claw( void )
{
	m_fDidClaw = true;

	CBaseEntity *pHurt = CheckTraceHullAttack( 80, (int)GetSkillValue( "stuka_dmg_slash" ), DMG_SLASH | DMG_POISON );
	if( !pHurt )
	{
		EmitSoundScript( "Stukabat.AttackMiss" );
		return;
	}

	if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
		pHurt->pev->punchangle = Vector( 5, 0, -18 );
	EmitSoundScript( "Stukabat.AttackHit" );
}

void CStukabat::Spit( void )
{
	EmitSoundScript( "Stukabat.Attack" );
	CSoundEnt::InsertSound( bits_SOUND_COMBAT, GetAbsOrigin(), 384, 0.3f );

	UTIL_MakeVectors( GetAbsAngles() );
	const Vector forward = gpGlobals->v_forward;
	const Vector up = gpGlobals->v_up;
	const Vector vecMouth = GetAbsOrigin() + forward * 32.0f;

	Vector vecDir = ( m_hEnemy != NULL ? m_hEnemy->EyePosition() : m_vecEnemyLKP ) - vecMouth;
	const float time = vecDir.Length() / STUKABAT_BOMB_SPEED;
	if( time <= 0.0f )
		return;

	// a throw that makes up for the gravity
	vecDir = vecDir / time;
	vecDir.z += CVAR_GET_FLOAT( "sv_gravity" ) * time * 0.5f;

	CBaseEntity *pBomb = CBaseEntity::Create( "stukabomb", vecMouth, GetAbsAngles(), edict() );
	if( pBomb )
	{
		pBomb->SetAbsVelocity( vecDir );
		pBomb->SetAbsAngles( UTIL_VecToAngles( vecDir ));
	}

	for( int i = 0; i < 4; i++ )
	{
		Vector vecSpray = ( forward + up ).Normalize();
		vecSpray.x += RANDOM_FLOAT( -0.6f, 0.6f );
		vecSpray.y += RANDOM_FLOAT( -0.6f, 0.6f );
		vecSpray.z += RANDOM_FLOAT( -0.6f, 0.6f );
		UTIL_BloodStream( vecMouth, vecSpray.Normalize(), BLOOD_COLOR_YELLOW, 100 );
	}
	m_flNextBomb = gpGlobals->time + RANDOM_FLOAT( 4.0f, 8.0f );
}

void CStukabat::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case STUKABAT_AE_BOMB:
		Spit();
		break;
	case STUKABAT_AE_CLAW:
		Claw();
		break;
	case STUKABAT_AE_FLAPSOUND:
		EmitSoundScript( "Stukabat.Flap" );
		break;
	case 8:	// wing beat
		break;
	default:
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

int CStukabat::SequenceForActivity( Activity activity )
{
	int sequence = ACTIVITY_NOT_AVAILABLE;

	if( activity == ACT_RANGE_ATTACK2 )
		sequence = LookupSequence( "Attack_claw" );
	else if( activity == ACT_SMALL_FLINCH && pev->movetype != MOVETYPE_FLY )
		sequence = LookupSequence( "Flinch_on_ground" );

	return sequence != ACTIVITY_NOT_AVAILABLE ? sequence : CBaseMonster::SequenceForActivity( activity );
}

void CStukabat::SetActivity( Activity NewActivity )
{
	if( NewActivity == ACT_IDLE && m_iMode != STUKABAT_MODE_ON_CEILING )
		NewActivity = pev->movetype == MOVETYPE_STEP && FBitSet( pev->flags, FL_ONGROUND ) ? ACT_CROUCHIDLE : ACT_HOVER;

	CBaseMonster::SetActivity( NewActivity );
}

void CStukabat::Stop( void )
{
	m_IdealActivity = GetStoppedActivity();
	m_flFlightSpeed = 0;
	SetAbsVelocity( g_vecZero );
	m_vecSaveVelocity = g_vecZero;
}

void CStukabat::MonsterThink( void )
{
	CBaseMonster::MonsterThink();

	// the corpse falls by itself
	if( HasMemory( bits_MEMORY_KILLED ) || pev->deadflag != DEAD_NO || m_IdealMonsterState == MONSTERSTATE_PRONE )
		return;

	const Vector vecDir = ( m_Route[m_iRouteIndex].vecLocation - GetAbsOrigin()).Normalize();

	if( m_flFlightSpeed <= 0 )
		m_vecSaveVelocity = g_vecZero;
	else if( m_IdealActivity == ACT_RANGE_ATTACK1 || m_IdealActivity == ACT_RANGE_ATTACK2 )
		m_vecSaveVelocity = vecDir * 60.0f;
	else
		m_vecSaveVelocity = vecDir * ( m_flFlightSpeed * 0.2f ) + m_vecSaveVelocity * 0.8f;

	if( pev->movetype == MOVETYPE_FLY )
		SetAbsVelocity( m_vecSaveVelocity );

	if( m_MonsterState == MONSTERSTATE_IDLE || m_MonsterState == MONSTERSTATE_ALERT || m_MonsterState == MONSTERSTATE_HUNT )
	{
		if( gpGlobals->time > m_flStopTime && m_iMode != STUKABAT_MODE_ON_CEILING )
			SetActiveMode( STUKABAT_MODE_GOING_TO_PERCH );

		if( m_iMode == STUKABAT_MODE_FLYING )
			SetActiveMode( STUKABAT_MODE_WAITING );
	}
	else
	{
		if( HasConditions( bits_COND_SEE_ENEMY ))
			m_flStopTime = gpGlobals->time + 5.0f;

		if( m_iMode != STUKABAT_MODE_WAITING && m_iMode != STUKABAT_MODE_FLYING )
			SetActiveMode( STUKABAT_MODE_FLYING );
	}
}

BOOL CStukabat::ShouldAdvanceRoute( float flWaypointDist )
{
	const Vector delta = m_Route[m_iRouteIndex].vecLocation - GetAbsOrigin();

	return ( FBitSet( pev->flags, FL_ONGROUND ) ? delta.Length2D() : delta.Length()) <= 8.0f;
}

int CStukabat::CheckLocalMove( const Vector &vecStart, const Vector &vecEnd, CBaseEntity *pTarget, float *pflDist )
{
	if( pev->movetype == MOVETYPE_STEP )
		return CBaseMonster::CheckLocalMove( vecStart, vecEnd, pTarget, pflDist );

	TraceResult tr;
	TRACE_MONSTER_HULL( edict(), vecStart, vecEnd, dont_ignore_monsters, edict(), &tr );

	if( pflDist )
		*pflDist = ( tr.vecEndPos - vecStart ).Length();

	if( tr.fStartSolid || tr.flFraction < 1.0f )
		return pTarget && pTarget->edict() == gpGlobals->trace_ent ? LOCALMOVE_VALID : LOCALMOVE_INVALID;

	return LOCALMOVE_VALID;
}

void CStukabat::Move( float flInterval )
{
	if( pev->movetype == MOVETYPE_STEP )
	{
		m_flFlightSpeed = 0;
		CBaseMonster::Move( flInterval );
		return;
	}

	if( m_flFlightSpeed < 10.0f )
		m_flFlightSpeed = STUKABAT_SPEED;

	if( FRouteClear( ))
	{
		TaskFail();
		return;
	}

	if( m_flMoveWaitFinished > gpGlobals->time )
		return;

	const Vector delta = m_Route[m_iRouteIndex].vecLocation - GetAbsOrigin();
	const Vector vecDir = delta.Normalize();
	const float distance = delta.Length();
	const float checkDistance = Q_min( distance, 200.0f );
	const int type = m_Route[m_iRouteIndex].iType & ~( bits_MF_NOT_TO_MASK );
	CBaseEntity *pTarget = NULL;

	if( type == bits_MF_TO_ENEMY )
		pTarget = m_hEnemy;
	else if( type == bits_MF_TO_TARGETENT )
		pTarget = m_hTargetEnt;

	float travelled = 0;
	if( CheckLocalMove( GetAbsOrigin(), GetAbsOrigin() + vecDir * checkDistance, pTarget, &travelled ) != LOCALMOVE_VALID )
	{
		Stop();

		// try to get around
		Vector vecApex;
		if( FTriangulate( GetAbsOrigin(), m_Route[m_iRouteIndex].vecLocation, distance, pTarget, &vecApex ))
		{
			InsertWaypoint( vecApex, bits_MF_TO_DETOUR );
			RouteSimplify( pTarget );
		}
		else if( FRefreshRoute( ))
		{
			m_flMoveWaitFinished = gpGlobals->time + 0.3f;
		}
		else
		{
			TaskFail();
			m_flMoveWaitFinished = gpGlobals->time + 0.5f;
		}
		return;
	}

	m_flGroundSpeed = m_flFlightSpeed;

	if( ShouldAdvanceRoute( distance ))
		AdvanceRoute( distance );

	MoveExecute( pTarget, vecDir, flInterval );

	if( MovementIsComplete( ))
	{
		Stop();
		RouteClear();
	}
}

void CStukabat::MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval )
{
	if( pev->movetype != MOVETYPE_FLY )
	{
		CBaseMonster::MoveExecute( pTargetEnt, vecDir, flInterval );
		return;
	}

	if( m_IdealActivity != m_movementActivity )
		m_IdealActivity = m_movementActivity;

	MakeIdealYaw( GetAbsOrigin() + m_vecSaveVelocity );
	ChangeYaw( pev->yaw_speed );
}

float CStukabat::CeilingPos( const Vector &position, edict_t **ppHit )
{
	TraceResult tr;
	const Vector vecUp = position + Vector( 0, 0, 4096 );
	TRACE_MONSTER_HULL( edict(), position, vecUp, dont_ignore_monsters, edict(), &tr );

	*ppHit = tr.pHit;
	return tr.flFraction != 1.0f ? tr.vecEndPos.z : vecUp.z;
}

float CStukabat::FloorZ( const Vector &position )
{
	TraceResult tr;
	const Vector vecDown = position - Vector( 0, 0, 2048 );
	UTIL_TraceLine( position, vecDown, ignore_monsters, NULL, &tr );

	return tr.flFraction == 1.0f ? vecDown.z : tr.vecEndPos.z;
}

// a free place at a ceiling that is not the sky
bool CStukabat::FindPerchPosition( Vector position, Vector &perch )
{
	edict_t *pHit;
	position.z = CeilingPos( position, &pHit );

	if( pHit )
	{
		CBaseEntity *pEntity = CBaseEntity::Instance( pHit );
		if( pEntity && pEntity != this && pEntity->MyMonsterPointer( ))
			return false;
	}

	const Vector vecStart = position - Vector( 0, 0, 1 );
	const Vector vecEnd = position + Vector( 0, 0, pev->size.z * 2 );
	TraceResult tr;
	UTIL_TraceLine( vecStart, vecEnd, ignore_monsters, edict(), &tr );

	const char *pTexture = TRACE_TEXTURE( tr.pHit ? tr.pHit : ENT( 0 ), vecStart, vecEnd );
	if( pTexture && !stricmp( pTexture, "sky" ))
		return false;

	perch = position;
	return true;
}

bool CStukabat::FindPerchNode( float distance, Vector &perch )
{
	if( !WorldGraph.m_fGraphPresent || !WorldGraph.m_fGraphPointersSet )
		return false;

	for( int i = 0; i < WorldGraph.m_cNodes; i++ )
	{
		const int index = ( i + WorldGraph.m_iLastActiveIdleSearch ) % WorldGraph.m_cNodes;
		CNode &node = WorldGraph.Node( index );

		if( !( node.m_afNodeInfo & bits_NODE_AIR ))
			continue;

		WorldGraph.m_iLastActiveIdleSearch = index + 1;

		if(( GetAbsOrigin() - node.m_vecOrigin ).Length() < distance && FindPerchPosition( node.m_vecOrigin, perch ))
			return true;
	}
	return false;
}

void CStukabat::StartTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_RUN_PATH:
	case TASK_WALK_PATH:
		m_movementActivity = pev->movetype == MOVETYPE_FLY ? ACT_FLY : ACT_WALK;
		TaskComplete();
		break;
	case TASK_PLAY_SEQUENCE:
		switch( (int)pTask->flData )
		{
		case ACT_LEAP:	// takes off
			pev->movetype = MOVETYPE_FLY;
			ClearBits( pev->flags, FL_ONGROUND );
			SetBits( pev->flags, FL_FLY );
			pev->groundentity = NULL;
			SetActiveMode( STUKABAT_MODE_FLYING );	// no longer hangs
			break;
		case ACT_LAND:
			pev->movetype = MOVETYPE_STEP;
			ClearBits( pev->flags, FL_ONGROUND | FL_FLY );
			SetAbsVelocity( g_vecZero );
			break;
		case ACT_STAND:	// hangs itself up
			SetActiveMode( STUKABAT_MODE_ON_CEILING );
			SetAbsVelocity( g_vecZero );
			m_flFlightSpeed = 0;
			break;
		}
		CBaseMonster::StartTask( pTask );
		break;
	case TASK_STUKA_FIND_PERCH:
	{
		Vector perch = GetAbsOrigin();

		if(( FindPerchNode( 1024.0f, perch ) || FindPerchPosition( perch, perch )) && MoveToLocation( ACT_FLY, 0, perch ))
		{
			TaskComplete();
		}
		else
		{
			m_flStopTime = gpGlobals->time + 5.0f;	// try again later
			TaskFail();
		}
		break;
	}
	case TASK_STUKA_FIND_GROUND:
	{
		Vector vecFloor = GetAbsOrigin();
		vecFloor.z = FloorZ( vecFloor );

		if( MoveToLocation( ACT_FLY, 0, vecFloor ))
			TaskComplete();
		else
			TaskFail();
		break;
	}
	case TASK_STUKA_FALL:
		pev->movetype = MOVETYPE_TOSS;
		pev->groundentity = NULL;
		ClearBits( pev->flags, FL_ONGROUND | FL_FLY );
		pev->angles.x = pev->angles.z = 0;
		m_IdealActivity = ACT_FALL;
		break;
	case TASK_RANGE_ATTACK2:
		m_fDidClaw = false;
		CBaseMonster::StartTask( pTask );
		break;
	default:
		CBaseMonster::StartTask( pTask );
		break;
	}
}

void CStukabat::RunTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_STUKA_FALL:
		if( FBitSet( pev->flags, FL_ONGROUND ))
			TaskComplete();
		break;
	case TASK_RANGE_ATTACK2:
		// the usual model has no event for its claws
		if( !m_fDidClaw && pev->frame > 160.0f )
			Claw();
		CBaseMonster::RunTask( pTask );
		break;
	default:
		CBaseMonster::RunTask( pTask );
		break;
	}
}

Schedule_t *CStukabat::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_VICTORY_DANCE:
		return slStukaVictoryDance;
	case SCHED_DIE:
		return slStukaDie;
	case SCHED_STUKA_REST_PERCH:
		return slStukaRestPerch;
	case SCHED_STUKA_FREEROAM_NO_WAIT:
		return slStukaFreeroam;
	}
	return CBaseMonster::GetScheduleOfType( Type );
}

Schedule_t *CStukabat::GetSchedule( void )
{
	switch( m_MonsterState )
	{
	case MONSTERSTATE_COMBAT:
		if( pev->movetype == MOVETYPE_STEP )
			return slStukaTakeOff;

		if( HasConditions( bits_COND_ENEMY_DEAD ))
			break;

		if( HasAllConditions( bits_COND_NEW_ENEMY | bits_COND_LIGHT_DAMAGE ))
			return GetScheduleOfType( SCHED_SMALL_FLINCH );

		if( HasConditions( bits_COND_HEAVY_DAMAGE ))
			return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
		break;
	case MONSTERSTATE_ALERT:
		if( HasConditions( bits_COND_ENEMY_DEAD ))
			return GetScheduleOfType( SCHED_VICTORY_DANCE );
		// fall through
	case MONSTERSTATE_IDLE:
		if( HasConditions( bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE ))
		{
			SetActiveMode( STUKABAT_MODE_FLYING );
			return GetScheduleOfType( SCHED_SMALL_FLINCH );
		}

		if( pev->movetype == MOVETYPE_STEP || pev->groundentity != NULL )
			return slStukaTakeOffAndFly;

		if( m_iMode == STUKABAT_MODE_GOING_TO_PERCH )
			return GetScheduleOfType( SCHED_STUKA_REST_PERCH );

		if( m_iMode == STUKABAT_MODE_ON_CEILING )
		{
			if( HasConditions( bits_COND_HEAR_SOUND ))
			{
				SetActiveMode( STUKABAT_MODE_FLYING );
				return GetScheduleOfType( SCHED_ALERT_FACE );
			}
			return GetScheduleOfType( SCHED_IDLE_STAND );
		}
		break;
	default:
		break;
	}

	return CBaseMonster::GetSchedule();
}
