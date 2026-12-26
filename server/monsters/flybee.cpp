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

// Flybee: a big flying animal of Xen. It circles its enemy, kicks, rams, shoots balls of energy and
// sets traps of lightning. Based on code by JujU. Ported from halflife-featureful.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "animation.h"
#include "flyingmonster.h"
#include "weapons.h"
#include "beam.h"
#include "env_sprite.h"
#include "soundent.h"
#include "decals.h"
#include "entity_sounds.h"
#include "visuals.h"
#include "skill_values.h"

#define FLYBEE_SPEED		150.0f
#define FLYBEE_PROBE_LENGTH	150.0f
#define FLYBALL_SPEED		1000.0f

#define FLYBEE_AE_HIT		1
#define FLYBEE_AE_ATTACK1	2	// balls
#define FLYBEE_AE_ATTACK2	3	// lightning

#define FLYBEE_SOUND( name, waves ) { name, CHAN_VOICE, waves, { 95, 105 }, 1.0f, 0.6f }

static const sound_script_default_t SOUNDS[] =
{
	{ "Flybee.Idle", CHAN_VOICE, { "ichy/ichy_idle1.wav", "ichy/ichy_idle2.wav", "ichy/ichy_idle3.wav", "ichy/ichy_idle4.wav" }, { 95, 105 }, 1.0f, 0.6f },
	{ "Flybee.Alert", CHAN_VOICE, { "ichy/ichy_alert2.wav", "ichy/ichy_alert3.wav" }, { 95, 105 }, 1.0f, 0.6f },
	{ "Flybee.Attack", CHAN_VOICE, { "ichy/ichy_attack1.wav", "ichy/ichy_attack2.wav" }, { 95, 105 }, 1.0f, 0.6f },
	{ "Flybee.Bite", CHAN_WEAPON, { "ichy/ichy_bite1.wav", "ichy/ichy_bite2.wav" }, { 95, 105 }, 1.0f, 0.6f },
	{ "Flybee.Pain", CHAN_VOICE, { "ichy/ichy_pain2.wav", "ichy/ichy_pain3.wav", "ichy/ichy_pain5.wav" }, { 95, 105 }, 1.0f, 0.6f },
	{ "Flybee.Die", CHAN_VOICE, { "ichy/ichy_die2.wav", "ichy/ichy_die4.wav" }, { 95, 105 }, 1.0f, 0.6f },
	{ "Flybee.Beam", CHAN_STATIC, { "debris/beamstart4.wav" }, { 90, 99 }, 0.9f },
	{ "Flybee.Zap", CHAN_BODY, { "debris/beamstart14.wav" }, { 90, 99 }, 0.9f },
	{ "Flybee.Electro", CHAN_STATIC, { "weapons/electro4.wav" }, { 90, 99 }, 0.3f },
};

static const visual_default_t VISUAL_ZAP_WAVE = visual_default_t( "Flybee.ZapWave" ).Model( "sprites/shockwave.spr" )
	.Life( 0.2f ).Beam( 16, 0 ).Color( 206, 118, 255 ).Alpha( 80 );

//=========================================================
// ball of energy
//=========================================================
class CFlyBall : public CBaseEntity
{
	DECLARE_CLASS( CFlyBall, CBaseEntity );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void EXPORT AnimateThink( void );
	void EXPORT ExplodeTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();
};

static const visual_default_t VISUAL_BALL = visual_default_t( "Flybee.Ball" ).Model( "sprites/muz7.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 190 ).Scale( 0.2f );
static const visual_default_t VISUAL_BALL_TRAIL = visual_default_t( "Flybee.BallTrail" ).Model( "sprites/xspark3.spr" )
	.Framerate( 22.0f ).Scale( 0.2f ).RenderMode( kRenderTransAdd ).Color( 230, 255, 230 ).Alpha( 150 );
static const visual_default_t VISUAL_ZAP = visual_default_t( "Flybee.Zap" ).Model( "sprites/nhth1.spr" )
	.Framerate( 10.0f ).Scale( 0.8f ).RenderMode( kRenderTransAdd ).Color( 230, 255, 230 ).Alpha( 150 );
static const visual_default_t VISUAL_ZAP_BEAM = visual_default_t( "Flybee.ZapBeam" ).Model( "sprites/laserbeam.spr" )
	.Color( 206, 118, 254 ).Alpha( 192 ).Beam( 8, 30 ).Life( 0.35f );
static const visual_default_t VISUAL_ZAP_BEAM_ALT = visual_default_t( "Flybee.ZapBeamAlt" ).Model( "sprites/laserbeam.spr" )
	.Color( 223, 224, 255 ).Alpha( 192 ).Beam( 8, 30 ).Life( 0.35f );

LINK_ENTITY_TO_CLASS( flyball, CFlyBall );

BEGIN_DATADESC( CFlyBall )
	DEFINE_FUNCTION( AnimateThink ),
	DEFINE_FUNCTION( ExplodeTouch ),
END_DATADESC()

void CFlyBall::Precache( void )
{
	PRECACHE_MODEL( "sprites/muz7.spr" );
	PrecacheVisual( VISUAL_BALL );
	PrecacheVisual( VISUAL_BALL_TRAIL );
}

void CFlyBall::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "flyball" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;
	SET_MODEL( edict(), "sprites/muz7.spr" );
	ApplyVisual( this, GetVisual( VISUAL_BALL ));
	UTIL_SetSize( pev, g_vecZero, g_vecZero );

	pev->dmgtime = gpGlobals->time;
	SetThink( &CFlyBall::AnimateThink );
	SetTouch( &CFlyBall::ExplodeTouch );
	SetNextThink( 0.1f );
}

void CFlyBall::AnimateThink( void )
{
	SetNextThink( 0.05f );

	const float age = gpGlobals->time - pev->dmgtime;
	if( age > 5.0f || GetAbsVelocity().Length() < 10.0f )
	{
		SetTouch( NULL );
		UTIL_Remove( this );
		return;
	}

	if( age > 0.0f && age < 0.9f )
	{
		const visual_t *visual = GetVisual( VISUAL_BALL_TRAIL );
		CSprite *pTrail = CreateSpriteFromVisual( visual, GetAbsOrigin( ));
		if( pTrail )
		{
			pTrail->AnimateAndDie( Visual_Pick( visual->framerate ));
			pTrail->Expand( 0.2f, 120.0f );
		}
	}
}

void CFlyBall::ExplodeTouch( CBaseEntity *pOther )
{
	SetTouch( NULL );

	TraceResult tr = UTIL_GetGlobalTrace();
	entvars_t *pevOwner = !FNullEnt( pev->owner ) ? VARS( pev->owner ) : pev;

	if( !pOther->pev->takedamage )
	{
		UTIL_DecalTrace( &tr, va( "{smscorch%d", RANDOM_LONG( 1, 3 )));
		if( UTIL_PointContents( GetAbsOrigin()) != CONTENTS_WATER )
			UTIL_Sparks( tr.vecEndPos );
	}
	else if( pOther->pev != pevOwner )
	{
		ClearMultiDamage();
		pOther->TraceAttack( pevOwner, GetSkillValue( "flybee_dmg_flyball" ), GetAbsVelocity().Normalize(), &tr, DMG_ENERGYBEAM );
		ApplyMultiDamage( pev, pevOwner );
	}
	EmitSoundScript( "Flybee.Electro" );

	// stays for a moment so that the sound is heard
	pev->effects |= EF_NODRAW;
	pev->solid = SOLID_NOT;
	SetAbsVelocity( g_vecZero );
	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( 0.2f );
}

//=========================================================
// trap of lightning: bursts after half a second
//=========================================================
class CFlybeeZapBomb : public CBaseEntity
{
	DECLARE_CLASS( CFlybeeZapBomb, CBaseEntity );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void EXPORT ChargeThink( void );
	void EXPORT FadeThink( void );

	DECLARE_DATADESC();

private:
	void Animate( void );
	float	m_flBurstTime;
};

LINK_ENTITY_TO_CLASS( flybee_zapbomb, CFlybeeZapBomb );

BEGIN_DATADESC( CFlybeeZapBomb )
	DEFINE_FIELD( m_flBurstTime, FIELD_TIME ),
	DEFINE_FUNCTION( ChargeThink ),
	DEFINE_FUNCTION( FadeThink ),
END_DATADESC()

void CFlybeeZapBomb::Precache( void )
{
	PRECACHE_MODEL( "sprites/nhth1.spr" );
	PrecacheVisual( VISUAL_ZAP );
	PrecacheVisual( VISUAL_ZAP_WAVE );
}

void CFlybeeZapBomb::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "flybee_zapbomb" );
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	SET_MODEL( edict(), "sprites/nhth1.spr" );
	ApplyVisual( this, GetVisual( VISUAL_ZAP ));

	m_flBurstTime = gpGlobals->time + 0.5f;
	SetThink( &CFlybeeZapBomb::ChargeThink );
	SetNextThink( 0.1f );
}

void CFlybeeZapBomb::Animate( void )
{
	const int frames = MODEL_FRAMES( pev->modelindex );
	if( frames > 0 )
		pev->frame = fmod( pev->frame + 1.0f, (float)frames );
}

void CFlybeeZapBomb::ChargeThink( void )
{
	Animate();
	SetNextThink( 0.1f );

	if( gpGlobals->time < m_flBurstTime )
		return;

	CBaseEntity *pOwner = CBaseEntity::Instance( pev->owner );
	entvars_t *pevOwner = pOwner ? pOwner->pev : pev;
	const float damage = GetSkillValue( "flybee_dmg_beam" );

	SendVisualWave( GetAbsOrigin(), 1000.0f, GetVisual( VISUAL_ZAP_WAVE ));
	::RadiusDamage( GetAbsOrigin(), pev, pevOwner, damage, damage * 2.5f, pOwner ? pOwner->Classify() : CLASS_NONE, DMG_SHOCK );
	EmitSoundScript( "Flybee.Zap" );
	SetThink( &CFlybeeZapBomb::FadeThink );
}

void CFlybeeZapBomb::FadeThink( void )
{
	pev->scale += 0.08f;
	pev->renderamt -= 12.0f;

	if( pev->renderamt <= 0 )
	{
		UTIL_Remove( this );
		return;
	}
	Animate();
	SetNextThink( 0.1f );
}

//=========================================================
// the monster
//=========================================================
enum
{
	TASK_FLYBEE_CIRCLE_ENEMY = LAST_COMMON_TASK + 1,
	TASK_FLYBEE_SWIM,
	TASK_FLYBEE_STOP_MOVING,
	TASK_FLYBEE_RUN_ATTACK,
	TASK_FLYBEE_RANGE_ATTACK2,
};

class CFlybee : public CFlyingMonster
{
	DECLARE_CLASS( CFlybee, CFlyingMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_ALIEN_MONSTER; }
	void SetYawSpeed( void ) override { pev->yaw_speed = 100; }

	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;

	BOOL CheckMeleeAttack1( float flDot, float flDist ) override { return flDist <= 64.0f; }
	BOOL CheckMeleeAttack2( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckRangeAttack1( float flDot, float flDist ) override
	{
		return !HasConditions( bits_COND_ENEMY_OCCLUDED ) && flDot > -0.7f && m_flNextBallAttack <= gpGlobals->time;
	}
	BOOL CheckRangeAttack2( float flDot, float flDist ) override
	{
		return !HasConditions( bits_COND_ENEMY_OCCLUDED ) && flDot > -0.7f && m_flNextAttack <= gpGlobals->time;
	}

	Activity GetStoppedActivity( void ) override { return pev->movetype != MOVETYPE_FLY ? ACT_IDLE : ACT_WALK; }
	void MonsterThink( void ) override;
	void MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval ) override { m_vecSaveVelocity = vecDir * m_flightSpeed; }
	void Stop( void ) override { m_flightSpeed = 80.0f; }
	float ChangeYaw( int speed ) override;

	void IdleSound( void ) override { EmitSoundScript( "Flybee.Idle" ); }
	void AlertSound( void ) override { EmitSoundScript( "Flybee.Alert" ); }
	void PainSound( void ) override { EmitSoundScript( "Flybee.Pain" ); }
	void DeathSound( void ) override { EmitSoundScript( "Flybee.Die" ); }

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	void Swim( void );
	void FlyAwayFromGround( void );
	Vector Probe( const Vector &vecProbe, const Vector &vecVelocity );
	Vector SteeringVector( const Vector &vecStart, const Vector &vecVelocity );
	void SetSteeredVelocity( const Vector &vecSteering );
	void SmoothAngles( const Vector &vecVelocity );
	void CircleEnemy( void );
	void ShootBalls( void );
	void ShootBeams( void );

	Vector	m_vecSaveVelocity;
	float	m_flIdealDist;
	float	m_flMaxSpeed, m_flMinSpeed, m_flMaxDist;
	float	m_flNextAlert;
	float	m_flNextBallAttack;
	float	m_flRollMemory;
};

LINK_ENTITY_TO_CLASS( monster_flybee, CFlybee );

BEGIN_DATADESC( CFlybee )
	DEFINE_FIELD( m_vecSaveVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( m_flIdealDist, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMinSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxDist, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextAlert, FIELD_TIME ),
	DEFINE_FIELD( m_flNextBallAttack, FIELD_TIME ),
	// the speed of the base class is not saved there
	DEFINE_FIELD( m_flightSpeed, FIELD_FLOAT ),
END_DATADESC()

static Task_t tlFlybeeSwim[] =
{
	{ TASK_SET_ACTIVITY,	(float)ACT_WALK },
	{ TASK_FLYBEE_SWIM,	0 },
};
static Schedule_t slFlybeeSwim[] =
{
	{ tlFlybeeSwim, ARRAYSIZE( tlFlybeeSwim ),
	bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE | bits_COND_SEE_ENEMY | bits_COND_NEW_ENEMY | bits_COND_HEAR_SOUND,
	bits_SOUND_PLAYER | bits_SOUND_COMBAT, "FlybeeSwimAround" },
};

static Task_t tlFlybeeAgitated[] =
{
	{ TASK_STOP_MOVING,	0 },
	{ TASK_SET_ACTIVITY,	(float)ACT_WALK },
	{ TASK_WAIT,		2.0f },
};
static Schedule_t slFlybeeAgitated[] =
{
	{ tlFlybeeAgitated, ARRAYSIZE( tlFlybeeAgitated ), 0, 0, "FlybeeSwimAgitated" },
};

static Task_t tlFlybeeCircle[] =
{
	{ TASK_SET_ACTIVITY,		(float)ACT_WALK },
	{ TASK_FLYBEE_CIRCLE_ENEMY,	0 },
};
static Schedule_t slFlybeeCircle[] =
{
	{ tlFlybeeCircle, ARRAYSIZE( tlFlybeeCircle ),
	bits_COND_NEW_ENEMY | bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE | bits_COND_CAN_MELEE_ATTACK1 |
	bits_COND_CAN_RANGE_ATTACK1 | bits_COND_CAN_RANGE_ATTACK2, 0, "FlybeeCircleEnemy" },
};

static Task_t tlFlybeeDie[] =
{
	{ TASK_STOP_MOVING,	0 },
	{ TASK_SOUND_DIE,	0 },
	{ TASK_DIE,		0 },
};
static Schedule_t slFlybeeDie[] =
{
	{ tlFlybeeDie, ARRAYSIZE( tlFlybeeDie ), 0, 0, "FlybeeDie" },
};

static Task_t tlFlybeeBalls[] =
{
	{ TASK_FLYBEE_STOP_MOVING,	0 },
	{ TASK_FACE_ENEMY,		0 },
	{ TASK_RANGE_ATTACK1,		0 },
};
static Schedule_t slFlybeeBalls[] =
{
	{ tlFlybeeBalls, ARRAYSIZE( tlFlybeeBalls ), bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE, 0, "FlybeeRangeAttack1" },
};

static Task_t tlFlybeeBeams[] =
{
	{ TASK_FLYBEE_STOP_MOVING,	0 },
	{ TASK_FACE_ENEMY,		0 },
	{ TASK_FLYBEE_RANGE_ATTACK2,	0 },
};
static Schedule_t slFlybeeBeams[] =
{
	{ tlFlybeeBeams, ARRAYSIZE( tlFlybeeBeams ), bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE, 0, "FlybeeRangeAttack2" },
};

static Task_t tlFlybeeRam[] =
{
	{ TASK_FLYBEE_STOP_MOVING,	0 },
	{ TASK_FLYBEE_RUN_ATTACK,	0 },
};
static Schedule_t slFlybeeRam[] =
{
	{ tlFlybeeRam, ARRAYSIZE( tlFlybeeRam ),
	bits_COND_ENEMY_DEAD | bits_COND_CAN_MELEE_ATTACK1 | bits_COND_HEAVY_DAMAGE, 0, "FlybeeRunAttack" },
};

static Task_t tlFlybeeKick[] =
{
	{ TASK_FLYBEE_STOP_MOVING,	0 },
	{ TASK_FACE_ENEMY,		0 },
	{ TASK_MELEE_ATTACK1,		0 },
};
static Schedule_t slFlybeeKick[] =
{
	{ tlFlybeeKick, ARRAYSIZE( tlFlybeeKick ), bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD, 0, "FlybeeMeleeAttack" },
};

DEFINE_CUSTOM_SCHEDULES( CFlybee )
{
	slFlybeeSwim,
	slFlybeeAgitated,
	slFlybeeCircle,
	slFlybeeDie,
	slFlybeeBalls,
	slFlybeeBeams,
	slFlybeeRam,
	slFlybeeKick,
}; IMPLEMENT_CUSTOM_SCHEDULES( CFlybee, CFlyingMonster );

void CFlybee::Spawn( void )
{
	Precache();

	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/flybee.mdl" );
	UTIL_SetSize( pev, Vector( -24, -24, 0 ), Vector( 24, 24, 24 ));

	pev->solid = SOLID_BBOX;
	pev->movetype = MOVETYPE_FLY;
	SetBits( pev->flags, FL_FLY );
	m_bloodColor = BLOOD_COLOR_YELLOW;
	if( !pev->health )
		pev->health = GetSkillValue( "flybee_health" );
	pev->view_ofs = Vector( 0, 0, 16 );
	m_flFieldOfView = VIEW_FIELD_WIDE;
	m_MonsterState = MONSTERSTATE_NONE;
	m_flightSpeed = FLYBEE_SPEED;
	m_momentum = 2.5f;
	m_afCapability = bits_CAP_MELEE_ATTACK1 | bits_CAP_RANGE_ATTACK1 | bits_CAP_RANGE_ATTACK2 | bits_CAP_SWIM;

	MonsterInit();

	m_flIdealDist = 384.0f;
	m_flMaxDist = 384.0f;
	m_flMinSpeed = 80.0f;
	m_flMaxSpeed = GetSkillValue( "flybee_maxspeed" ) * 0.75f;

	UTIL_MakeVectors( GetAbsAngles( ));
	m_vecSaveVelocity = gpGlobals->v_forward * m_flightSpeed;
	SetAbsVelocity( m_vecSaveVelocity );
}

void CFlybee::Precache( void )
{
	PRECACHE_MODEL( pev->model ? (char *)STRING( pev->model ) : "models/flybee.mdl" );
	PrecacheVisual( VISUAL_ZAP_BEAM );
	PrecacheVisual( VISUAL_ZAP_BEAM_ALT );
	for( const sound_script_default_t &sound : SOUNDS )
		PrecacheSoundScript( sound );
	UTIL_PrecacheOther( "flybee_zapbomb" );
	UTIL_PrecacheOther( "flyball" );
}

void CFlybee::ShootBalls( void )
{
	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector vecRight = gpGlobals->v_right;
	const Vector vecSrc = GetAbsOrigin() + gpGlobals->v_up * 24.0f + gpGlobals->v_forward * 32.0f;
	const Vector vecEnemy = m_hEnemy != NULL ? m_hEnemy->Center() : m_vecEnemyLKP;
	const Vector vecAim = ( vecEnemy - vecSrc ).Normalize();

	const float offsets[] = { 30.0f, 10.0f, -30.0f, -10.0f };
	for( float offset : offsets )
	{
		const Vector vecStart = vecSrc + vecRight * offset;
		UTIL_MakeVectors( UTIL_VecToAngles( vecAim ));
		const Vector vecDir = ( vecAim + gpGlobals->v_right * ( RANDOM_FLOAT( -1.0f, 1.0f ) * 0.05f )
			+ gpGlobals->v_up * ( RANDOM_FLOAT( -1.0f, 1.0f ) * 0.05f )).Normalize();

		CBaseEntity *pBall = CBaseEntity::Create( "flyball", vecStart, UTIL_VecToAngles( vecDir ), edict() );
		if( pBall )
			pBall->SetAbsVelocity( vecDir * FLYBALL_SPEED );
	}

	m_flNextBallAttack = gpGlobals->time + RANDOM_FLOAT( 2.5f, 4.5f );
	m_flNextAttack = Q_max( gpGlobals->time + 1.0f, m_flNextAttack );
}

void CFlybee::ShootBeams( void )
{
	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector vecStart = GetAbsOrigin() + gpGlobals->v_up * 24.0f + gpGlobals->v_forward * 32.0f;
	const Vector vecTarget = m_hEnemy != NULL ? m_hEnemy->Center() : vecStart + gpGlobals->v_forward * 256.0f;

	TraceResult tr;
	UTIL_TraceLine( vecStart, vecTarget, dont_ignore_monsters, dont_ignore_glass, edict(), &tr );

	for( int i = 0; i < 4; i++ )
	{
		const visual_t *visual = GetVisual( RANDOM_LONG( 0, 1 ) ? VISUAL_ZAP_BEAM : VISUAL_ZAP_BEAM_ALT );
		CBeam *pBeam = CreateBeamFromVisual( visual );
		if( !pBeam )
			continue;
		pBeam->SetStartPos( vecStart );
		pBeam->SetEndPos( tr.vecEndPos );
		pBeam->RelinkBeam();
		pBeam->LiveForTime( Visual_Pick( visual->life ));
		pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
	}

	m_flNextAttack = gpGlobals->time + RANDOM_FLOAT( 3.0f, 5.0f );
	m_flNextBallAttack = Q_max( gpGlobals->time + 1.0f, m_flNextBallAttack );

	// the flybee owns the trap, its kind is not hurt
	CBaseEntity::Create( "flybee_zapbomb", tr.vecEndPos, g_vecZero, edict() );
	EmitSoundScript( "Flybee.Beam" );
}

void CFlybee::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case FLYBEE_AE_HIT:
	{
		CBaseEntity *pHurt = CheckTraceHullAttack( 70, (int)GetSkillValue( "flybee_dmg_kick" ), DMG_CLUB );
		if( pHurt && FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
			pHurt->pev->punchangle.z = 25;
		EmitSoundScript( "Flybee.Bite" );
		break;
	}
	case FLYBEE_AE_ATTACK1:
		ShootBalls();
		break;
	case FLYBEE_AE_ATTACK2:
		ShootBeams();
		break;
	default:
		CFlyingMonster::HandleAnimEvent( pEvent );
		break;
	}
}

Schedule_t *CFlybee::GetSchedule( void )
{
	switch( m_MonsterState )
	{
	case MONSTERSTATE_IDLE:
		m_flightSpeed = 80.0f;
		return GetScheduleOfType( SCHED_IDLE_WALK );
	case MONSTERSTATE_ALERT:
		m_flightSpeed = 150.0f;
		return GetScheduleOfType( SCHED_IDLE_WALK );
	case MONSTERSTATE_COMBAT:
	{
		m_flMaxSpeed = GetSkillValue( "flybee_maxspeed" );

		if( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
			return GetScheduleOfType( SCHED_MELEE_ATTACK1 );

		const bool balls = HasConditions( bits_COND_CAN_RANGE_ATTACK1 );
		const bool beams = HasConditions( bits_COND_CAN_RANGE_ATTACK2 );

		if( beams && ( !balls || RANDOM_LONG( 0, 2 ) > 0 ))
			return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
		if( balls )
			return GetScheduleOfType( SCHED_RANGE_ATTACK1 );

		if( m_hEnemy != NULL && ( Center() - m_hEnemy->Center()).Length() <= 300.0f
			&& fabs( GetAbsOrigin().z - m_hEnemy->GetAbsOrigin().z ) <= 128.0f )
			return slFlybeeRam;

		if( HasConditions( bits_COND_HEAVY_DAMAGE ))
			m_flightSpeed = Q_min( m_flMaxSpeed, m_flightSpeed + 40.0f );
		return GetScheduleOfType( SCHED_STANDOFF );
	}
	default:
		return CFlyingMonster::GetSchedule();
	}
}

Schedule_t *CFlybee::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_IDLE_WALK:		return slFlybeeSwim;
	case SCHED_STANDOFF:		return slFlybeeCircle;
	case SCHED_FAIL:		return slFlybeeAgitated;
	case SCHED_DIE:			return slFlybeeDie;
	case SCHED_MELEE_ATTACK1:	return slFlybeeKick;
	case SCHED_RANGE_ATTACK1:	return slFlybeeBalls;
	case SCHED_RANGE_ATTACK2:	return slFlybeeBeams;
	case SCHED_CHASE_ENEMY:
		EmitSoundScript( "Flybee.Attack" );
		break;
	}
	return CFlyingMonster::GetScheduleOfType( Type );
}

void CFlybee::StartTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_FLYBEE_CIRCLE_ENEMY:
	case TASK_FLYBEE_SWIM:
		break;
	case TASK_SMALL_FLINCH:
		if( m_flIdealDist > 128.0f )
			m_flMaxDist = m_flIdealDist = 512.0f;
		CFlyingMonster::StartTask( pTask );
		break;
	case TASK_FLYBEE_STOP_MOVING:
		m_flightSpeed = 1.0f;
		if( m_IdealActivity == m_movementActivity )
			m_IdealActivity = GetStoppedActivity();
		RouteClear();
		TaskComplete();
		break;
	case TASK_FLYBEE_RUN_ATTACK:
		m_IdealActivity = ACT_CROUCH;
		m_flightSpeed = 128.0f;
		RouteClear();
		break;
	case TASK_DIE:
		pev->movetype = MOVETYPE_STEP;
		pev->angles.x = 0;
		UTIL_SetSize( pev, Vector( -8, -8, 0 ), Vector( 8, 8, 1 ));
		pev->deadflag = DEAD_DYING;
		CFlyingMonster::StartTask( pTask );
		break;
	case TASK_FLYBEE_RANGE_ATTACK2:
		m_IdealActivity = ACT_RANGE_ATTACK2;
		break;
	default:
		CFlyingMonster::StartTask( pTask );
		break;
	}
}

// swims around the enemy, farther off when it is seen and closer when not
void CFlybee::CircleEnemy( void )
{
	if( !FVisible( m_hEnemy ))
	{
		m_flNextAlert = gpGlobals->time + 0.2f;
		return;
	}

	const Vector vecFrom = m_hEnemy->EyePosition();
	const Vector vecDelta = ( GetAbsOrigin() - vecFrom ).Normalize();
	Vector vecSwim = CrossProduct( vecDelta, Vector( 0, 0, 1 )).Normalize();

	if( DotProduct( vecSwim, m_vecSaveVelocity ) < 0 )
		vecSwim = vecSwim * -1.0f;

	Vector vecPos = vecFrom + vecDelta * m_flIdealDist + vecSwim * 32.0f;

	TraceResult tr;
	UTIL_TraceHull( vecFrom, vecPos, ignore_monsters, large_hull, m_hEnemy->edict(), &tr );
	if( tr.flFraction > 0.5f )
		vecPos = tr.vecEndPos;

	m_vecSaveVelocity = m_vecSaveVelocity * 0.8f + ( vecPos - GetAbsOrigin()).Normalize() * ( 0.2f * m_flightSpeed );

	if( m_hEnemy->FVisible( this ))
	{
		m_flNextAlert -= 0.1f;
		if( m_flIdealDist < m_flMaxDist )
			m_flIdealDist += 4.0f;
		if( m_flightSpeed < m_flMaxSpeed )
			m_flightSpeed += 40.0f;
	}
	else
	{
		m_flNextAlert += 0.1f;
		if( m_flIdealDist > 128.0f )
			m_flIdealDist -= 4.0f;
		if( m_flightSpeed > m_flMinSpeed )
			m_flightSpeed -= 3.0f;
	}

	if( m_flightSpeed < m_flMinSpeed )
		m_flightSpeed = 128.0f;
	m_flightSpeed = Q_min( m_flightSpeed, m_flMaxSpeed );
}

void CFlybee::RunTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_FLYBEE_CIRCLE_ENEMY:
		if( m_hEnemy == NULL )
		{
			TaskComplete();
			break;
		}
		CircleEnemy();
		if( m_flNextAlert < gpGlobals->time )
		{
			AlertSound();
			m_flNextAlert = gpGlobals->time + RANDOM_FLOAT( 3.0f, 5.0f );
		}
		break;
	case TASK_FLYBEE_RUN_ATTACK:
		if( m_fSequenceFinished && m_IdealActivity == ACT_CROUCH )
		{
			m_IdealActivity = ACT_RUN;
		}
		else if( m_fSequenceFinished )
		{
			TaskComplete();
		}
		else if( m_hEnemy == NULL )
		{
			TaskFail();
		}
		else
		{
			TraceResult tr;
			UTIL_TraceHull( GetAbsOrigin(), m_hEnemy->Center(), ignore_monsters, large_hull, m_hEnemy->edict(), &tr );
			if( tr.flFraction < 0.9f )
			{
				TaskFail();
				break;
			}
			m_vecSaveVelocity = ( tr.vecEndPos - GetAbsOrigin()).Normalize() * m_flightSpeed;
			m_flightSpeed = Q_min( m_flMaxSpeed, m_flightSpeed * 1.2f );
		}
		break;
	case TASK_FLYBEE_RANGE_ATTACK2:
		if( m_fSequenceFinished )
		{
			m_Activity = ACT_RESET;
			TaskComplete();
		}
		break;
	case TASK_FLYBEE_SWIM:
		if( m_fSequenceFinished )
			TaskComplete();
		break;
	case TASK_DIE:
		// flinches, then drops and hits the ground
		if(( m_IdealActivity == ACT_FALL || pev->frame >= 175.0f ) && m_IdealActivity != ACT_LAND
			&& ( FBitSet( pev->flags, FL_ONGROUND ) || pev->waterlevel == 3 ))
		{
			m_IdealActivity = ACT_LAND;
		}
		else if( pev->frame >= 175.0f && m_IdealActivity != ACT_LAND && m_IdealActivity != ACT_FALL )
		{
			StopAnimation();
			m_IdealActivity = ACT_FALL;
		}
		else if( m_fSequenceFinished && m_IdealActivity == ACT_LAND )
		{
			CFlyingMonster::RunTask( pTask );
			pev->deadflag = DEAD_DEAD;
		}
		break;
	default:
		CFlyingMonster::RunTask( pTask );
		break;
	}
}

void CFlybee::Killed( entvars_t *pevAttacker, int iGib )
{
	CFlyingMonster::Killed( pevAttacker, iGib );
	ClearBits( pev->flags, FL_FLY );
}

float CFlybee::ChangeYaw( int speed )
{
	if( pev->movetype == MOVETYPE_FLY )
	{
		const float diff = FlYawDiff();
		float target = 0;

		if( m_IdealActivity != GetStoppedActivity( ))
			target = diff < -20 ? 20.0f : ( diff > 20 ? -20.0f : 0.0f );

		pev->angles.z = UTIL_Approach( target, pev->angles.z, 22.0f );
	}
	return CBaseMonster::ChangeYaw( speed );
}

void CFlybee::MonsterThink( void )
{
	CFlyingMonster::MonsterThink();

	if( pev->deadflag == DEAD_NO && m_IdealMonsterState != MONSTERSTATE_SCRIPT && m_IdealMonsterState != MONSTERSTATE_PRONE )
		Swim();
}

void CFlybee::FlyAwayFromGround( void )
{
	pev->angles.x = 0.0f;
	pev->angles.y += RANDOM_FLOAT( -45, 45 );
	ClearBits( pev->flags, FL_ONGROUND );

	UTIL_MakeVectors( Vector( -pev->angles.x, pev->angles.y, pev->angles.z ));
	SetAbsVelocity( gpGlobals->v_forward * 200.0f + gpGlobals->v_up * 200.0f );
}

// what to add to the flight so that it does not hit what a probe runs into
Vector CFlybee::Probe( const Vector &vecProbe, const Vector &vecVelocity )
{
	Vector vecWall( 0, 0, -1 );
	float fraction;
	bool bumped = ProbeZ( GetAbsOrigin(), vecProbe, &fraction );

	if( bumped && vecProbe.z < GetAbsOrigin().z )
		vecWall = Vector( 0, 0, 1 );

	TraceResult tr;
	TRACE_MONSTER_HULL( edict(), GetAbsOrigin(), vecProbe, dont_ignore_monsters, edict(), &tr );
	if( tr.fAllSolid || tr.flFraction < 0.99f )
	{
		const float hit = bound( 0.0f, tr.flFraction, 1.0f );
		if( !bumped || hit < fraction )
		{
			fraction = hit;
			bumped = true;
			vecWall = tr.vecPlaneNormal;
		}
	}

	if( !bumped || ( m_hEnemy != NULL && tr.pHit == m_hEnemy->edict( )))
		return g_vecZero;

	const Vector vecDir = vecProbe - GetAbsOrigin();
	const Vector vecSteer = CrossProduct( CrossProduct( vecDir, vecWall ), vecDir );
	if( vecSteer.Length() < 0.001f )
		return g_vecZero;

	const float force = fabs( m_flightSpeed * ( 1.0f - fraction ) * DotProduct( vecWall.Normalize(), vecVelocity.Normalize( )));
	return vecSteer.Normalize() * force;
}

Vector CFlybee::SteeringVector( const Vector &vecStart, const Vector &vecVelocity )
{
	Vector angles = UTIL_VecToAngles( vecVelocity );
	UTIL_MakeVectors( angles );
	const Vector forward = gpGlobals->v_forward, right = gpGlobals->v_right, up = gpGlobals->v_up;
	const float length = FLYBEE_PROBE_LENGTH;

	Vector vecSum = Probe( vecStart + forward * length, vecVelocity );
	vecSum = vecSum + Probe( vecStart + ( forward + right ) * ( length / 3 ), vecVelocity );
	vecSum = vecSum + Probe( vecStart + ( forward - right ) * ( length / 3 ), vecVelocity );
	vecSum = vecSum + Probe( vecStart + ( forward + up ) * ( length / 3 ), vecVelocity );
	vecSum = vecSum + Probe( vecStart + ( forward - up ) * ( length / 3 ), vecVelocity );
	return vecSum;
}

void CFlybee::SetSteeredVelocity( const Vector &vecSteering )
{
	const Vector vecNew = ( m_vecSaveVelocity + vecSteering * 0.5f ).Normalize();

	UTIL_MakeVectors( Vector( -pev->angles.x, pev->angles.y, pev->angles.z ));
	const float dot = DotProduct( gpGlobals->v_forward, m_vecSaveVelocity.Normalize( ));

	float speed = 80.0f;
	if( dot > 0.5f )
		speed = m_flightSpeed;
	else if( dot > 0 )
		speed = m_flightSpeed * ( dot + 0.5f );

	m_vecSaveVelocity = vecNew * speed;
	SetAbsVelocity( m_vecSaveVelocity );
}

// turns the body into the flight and leans into curves
void CFlybee::SmoothAngles( const Vector &vecVelocity )
{
	Vector wanted = UTIL_VecToAngles( vecVelocity );
	if( wanted.x > 180 )
		wanted.x -= 360;
	// pitch of a model is the other way round
	wanted.x = -wanted.x;

	Vector angles = GetAbsAngles();
	angles.x = bound( -80.0f, (float)UTIL_Approach( wanted.x, angles.x, 5.0f ), 80.0f );

	const float maxTurn = m_flightSpeed * 0.1f;
	const float turn = bound( -maxTurn, (float)UTIL_AngleDiff( wanted.y, angles.y ), maxTurn );
	angles.y = UTIL_AngleMod( angles.y + turn );

	m_flRollMemory = m_flRollMemory * 0.8f + turn;
	SetBoneController( 0, -m_flRollMemory * 0.25f );

	angles.z = bound( -20.0f, angles.z - turn * 0.5f, 20.0f );
	angles.z = UTIL_Approach( 0.0f, angles.z, 2.0f );
	SetAbsAngles( angles );
}

void CFlybee::Swim( void )
{
	if( FBitSet( pev->flags, FL_ONGROUND ))
	{
		FlyAwayFromGround();
		return;
	}

	if( m_hEnemy != NULL && m_IdealActivity == ACT_WALK && m_flightSpeed < m_flMinSpeed )
		m_flightSpeed += 40.0f;

	SetSteeredVelocity( SteeringVector( GetAbsOrigin(), m_vecSaveVelocity ));
	SmoothAngles( m_vecSaveVelocity );
}
