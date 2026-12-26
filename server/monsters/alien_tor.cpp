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

// Tor: a warrior of Xen with a staff. It stabs and swings, shoots bursts of beams that lift the
// victim, slams the ground and calls alien grunts to help. Ported from halflife-featureful.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "squadmonster.h"
#include "schedule.h"
#include "animation.h"
#include "weapons.h"
#include "beam.h"
#include "env_sprite.h"
#include "soundent.h"
#include "entity_sounds.h"
#include "visuals.h"
#include "skill_values.h"
#include "entity_templates.h"

#define TOR_AE_SLAM		1
#define TOR_AE_STAFF_SWING	2
#define TOR_AE_SHOOT		3
#define TOR_AE_SUMMON		4
#define TOR_AE_STAFF_STAB	7
#define TOR_AE_STEP_RIGHT	10
#define TOR_AE_STEP_LEFT	11

#define TOR_MELEE_DISTANCE	100
#define TOR_MELEE_CHECK		88
#define TOR_MELEE_CHASE		300	// closer enemies are run down instead of shot at
#define TOR_SLAM_CHECK		150
#define TOR_SLAM_RADIUS		300
#define TOR_MAX_SHOTS		5	// bursts before a rest
#define TOR_SHOOT_RANGE		4096
#define TOR_SUMMON_DISTANCE	256.0f
#define TOR_SUMMON_HEIGHT	80.0f
#define TOR_MAX_CHILDREN	3
#define TOR_CHILD		"monster_alien_grunt"

static const sound_script_default_t SOUNDS[] =
{
	{ "Tor.Attack", CHAN_VOICE, { "tor/tor-attack1.wav", "tor/tor-attack2.wav" }, { 95, 105 } },
	{ "Tor.Idle", CHAN_VOICE, { "tor/tor-idle.wav", "tor/tor-idle2.wav", "tor/tor-idle3.wav" }, { 95, 105 } },
	{ "Tor.Alert", CHAN_VOICE, { "tor/tor-alerted.wav" }, { 100, 109 } },
	{ "Tor.Pain", CHAN_VOICE, { "tor/tor-pain.wav", "tor/tor-pain2.wav" }, { 100, 109 } },
	{ "Tor.Die", CHAN_VOICE, { "tor/tor-die.wav", "tor/tor-die2.wav" } },
	{ "Tor.LeftFoot", CHAN_BODY, { "tor/tor-foot.wav" }, { 90, 110 } },
	{ "Tor.RightFoot", CHAN_BODY, { "tor/tor-foot.wav" }, { 90, 110 } },
	{ "Tor.Slam", CHAN_WEAPON, { "houndeye/he_blast1.wav", "houndeye/he_blast2.wav", "houndeye/he_blast3.wav" }, { 95, 105 } },
	{ "Tor.Shoot", CHAN_WEAPON, { "tor/tor-staff-discharge.wav" } },
	{ "Tor.Summon", CHAN_WEAPON, { "tor/tor-summon.wav" } },
	{ "Tor.SummonPortal", CHAN_ITEM, { "debris/beamstart8.wav" } },
	{ "Tor.SummonSpawn", CHAN_ITEM, { "debris/beamstart7.wav" } },
	{ "Tor.AttackHit", CHAN_WEAPON, { "zombie/claw_strike1.wav", "zombie/claw_strike2.wav", "zombie/claw_strike3.wav" }, { 95, 104 } },
	{ "Tor.AttackMiss", CHAN_WEAPON, { "zombie/claw_miss1.wav", "zombie/claw_miss2.wav" }, { 95, 104 } },
};

static const visual_default_t VISUAL_SLAM = visual_default_t( "Tor.Slam" ).Model( "sprites/shockwave.spr" )
	.Life( 0.2f ).Beam( 12, 0 ).Color( 255, 255, 255 ).Alpha( 255 );
static const visual_default_t VISUAL_BEAM = visual_default_t( "Tor.Beam" ).Model( "sprites/xenobeam.spr" )
	.Color( 96, 128, 16 ).Alpha( 150 ).Beam( 50, 10, 150 ).Life( 0.5f );
static const visual_default_t VISUAL_BEAM2 = visual_default_t( "Tor.Beam2" ).Model( "sprites/xenobeam.spr" )
	.Color( 96, 255, 16 ).Alpha( 150 ).Beam( 50, 15, 150 ).BeamFlags( BEAM_FSINE ).Life( 0.5f );
static const visual_default_t VISUAL_SUMMON_BEAM = visual_default_t( "Tor.SummonBeam" ).Model( "sprites/xenobeam.spr" )
	.Life( 2.0f ).BeamFlags( BEAM_FSHADEOUT ).Color( 96, 255, 32 ).Alpha( 80 ).Beam( 30, 80 );
static const visual_default_t VISUAL_SUMMON_SPRITE = visual_default_t( "Tor.SummonSprite" ).Model( "sprites/exit1.spr" )
	.Scale( 2.0f ).RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 128 ).Framerate( 10.0f );

class CAlienTor : public CSquadMonster
{
	DECLARE_CLASS( CAlienTor, CSquadMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_ALIEN_MILITARY; }
	void SetYawSpeed( void ) override { pev->yaw_speed = 180; }
	void SetObjectCollisionBox( void ) override
	{
		pev->absmin = GetAbsOrigin() + Vector( -24, -24, 0 );
		pev->absmax = GetAbsOrigin() + Vector( 24, 24, 88 );
	}

	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;
	void StartTask( Task_t *pTask ) override;
	void MonsterThink( void ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;
	void UpdateOnRemove( void ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;

	BOOL CheckRangeAttack1( float flDot, float flDist ) override;
	BOOL CheckRangeAttack2( float flDot, float flDist ) override;
	BOOL CheckMeleeAttack1( float flDot, float flDist ) override;
	BOOL CheckMeleeAttack2( float flDot, float flDist ) override { return flDist <= TOR_MELEE_CHECK && flDot >= 0.7f; }

	void IdleSound( void ) override { EmitSoundScript( "Tor.Idle" ); }
	void AlertSound( void ) override { EmitSoundScript( "Tor.Alert" ); }
	void DeathSound( void ) override { EmitSoundScript( "Tor.Die" ); }
	void PainSound( void ) override;

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	void SlamAttack( void );
	void StaffHit( float punchPitch, float punchRoll, float forward, float right, float up );
	void ShootBurst( void );
	int CountChildren( void );
	bool GetSummonPos( Vector &pos );
	bool Blocked( const Vector &mins, const Vector &maxs );
	void StartSummon( void );
	void FinishSummon( void );
	void RemoveSummon( void );

	float	m_flNextSlam;
	float	m_flNextShoot;		// when shooting may begin again
	float	m_flNextBurstShot;	// 0 = no burst runs
	float	m_flNextPain;
	int	m_iShotsFired;
	int	m_iBurstShots;
	int	m_iFailedMelees;	// does not keep swinging at an enemy that steps back and forth
	float	m_flNextSummon;
	float	m_flNextSummonCheck;
	float	m_flSummonTime;		// 0 = nothing is called
	float	m_flSummonGiveUp;
	Vector	m_vecSummonPos;
	EHANDLE	m_hPortal;
	EHANDLE	m_hChildren[TOR_MAX_CHILDREN];
};

LINK_ENTITY_TO_CLASS( monster_alien_tor, CAlienTor );

BEGIN_DATADESC( CAlienTor )
	DEFINE_FIELD( m_flNextSlam, FIELD_TIME ),
	DEFINE_FIELD( m_flNextShoot, FIELD_TIME ),
	DEFINE_FIELD( m_flNextBurstShot, FIELD_TIME ),
	DEFINE_FIELD( m_flNextPain, FIELD_TIME ),
	DEFINE_FIELD( m_iShotsFired, FIELD_INTEGER ),
	DEFINE_FIELD( m_iBurstShots, FIELD_INTEGER ),
	DEFINE_FIELD( m_iFailedMelees, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextSummon, FIELD_TIME ),
	DEFINE_FIELD( m_flNextSummonCheck, FIELD_TIME ),
	DEFINE_FIELD( m_flSummonTime, FIELD_TIME ),
	DEFINE_FIELD( m_flSummonGiveUp, FIELD_TIME ),
	DEFINE_FIELD( m_vecSummonPos, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_hPortal, FIELD_EHANDLE ),
	DEFINE_AUTO_ARRAY( m_hChildren, FIELD_EHANDLE ),
END_DATADESC()

static Task_t tlTorSwing[] =
{
	{ TASK_STOP_MOVING, 0 },
	{ TASK_FACE_ENEMY, 0 },
	{ TASK_MELEE_ATTACK2, 0 },
};
static Schedule_t slTorSwing[] =
{
	{ tlTorSwing, ARRAYSIZE( tlTorSwing ),
	bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE | bits_COND_ENEMY_OCCLUDED, 0, "TorMeleeAttack" },
};

static Task_t tlTorShoot[] =
{
	{ TASK_STOP_MOVING, 0 },
	{ TASK_FACE_ENEMY, 0 },
	{ TASK_RANGE_ATTACK1, 0 },
};
static Schedule_t slTorShoot[] =
{
	{ tlTorShoot, ARRAYSIZE( tlTorShoot ),
	bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE | bits_COND_ENEMY_OCCLUDED | bits_COND_HEAR_SOUND,
	bits_SOUND_DANGER, "TorShootAttack" },
};

static Task_t tlTorSummon[] =
{
	{ TASK_STOP_MOVING, 0 },
	{ TASK_RANGE_ATTACK2, 0 },
};
static Schedule_t slTorSummon[] =
{
	{ tlTorSummon, ARRAYSIZE( tlTorSummon ), 0, 0, "TorSummonAttack" },
};

// cannot be interrupted
static Task_t tlTorSlam[] =
{
	{ TASK_STOP_MOVING, 0 },
	{ TASK_MELEE_ATTACK1, 0 },
};
static Schedule_t slTorSlam[] =
{
	{ tlTorSlam, ARRAYSIZE( tlTorSlam ), 0, 0, "TorSlamAttack" },
};

DEFINE_CUSTOM_SCHEDULES( CAlienTor )
{
	slTorSwing,
	slTorShoot,
	slTorSummon,
	slTorSlam,
}; IMPLEMENT_CUSTOM_SCHEDULES( CAlienTor, CSquadMonster );

void CAlienTor::Spawn( void )
{
	Precache();

	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/Tor.mdl" );
	UTIL_SetSize( pev, Vector( -24, -24, 0 ), Vector( 24, 24, 72 ));

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	if( !pev->health )
		pev->health = GetSkillValue( "tor_health" );
	pev->view_ofs = g_vecZero;
	m_flFieldOfView = VIEW_FIELD_WIDE;
	m_MonsterState = MONSTERSTATE_NONE;
	m_afCapability = bits_CAP_SQUAD | bits_CAP_DOORS_GROUP;

	MonsterInit();
}

void CAlienTor::Precache( void )
{
	PRECACHE_MODEL( pev->model ? (char *)STRING( pev->model ) : "models/Tor.mdl" );
	for( const sound_script_default_t &sound : SOUNDS )
		PrecacheSoundScript( sound );
	PrecacheVisual( VISUAL_SLAM );
	PrecacheVisual( VISUAL_BEAM );
	PrecacheVisual( VISUAL_BEAM2 );
	PrecacheVisual( VISUAL_SUMMON_BEAM );
	PrecacheVisual( VISUAL_SUMMON_SPRITE );
	UTIL_PrecacheOther( TOR_CHILD );
}

void CAlienTor::PainSound( void )
{
	if( m_flNextPain > gpGlobals->time )
		return;
	m_flNextPain = gpGlobals->time + 0.6f;
	EmitSoundScript( "Tor.Pain" );
}

// the armour takes most of bullets and blows
void CAlienTor::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if( ptr->iHitgroup != 10 || !( bitsDamageType & ( DMG_BULLET | DMG_SLASH | DMG_CLUB )))
	{
		CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if( pev->dmgtime != gpGlobals->time || RANDOM_LONG( 0, 10 ) < 1 )
	{
		UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 1.0f, 2.0f ));
		pev->dmgtime = gpGlobals->time;
	}

	ptr->iHitgroup = HITGROUP_GENERIC;
	// a little damage stays so that it notices the attack
	AddMultiDamage( pevAttacker, this, Q_max( 0.1f, flDamage - 20.0f ), bitsDamageType );
}

void CAlienTor::StaffHit( float punchPitch, float punchRoll, float forward, float right, float up )
{
	CBaseEntity *pHurt = CheckTraceHullAttack( TOR_MELEE_DISTANCE, (int)GetSkillValue( "tor_punch" ), DMG_SLASH );
	if( !pHurt )
	{
		m_iFailedMelees++;
		EmitSoundScript( "Tor.AttackMiss" );
		return;
	}

	m_iFailedMelees = 0;
	EmitSoundScript( "Tor.AttackHit" );
	if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
	{
		UTIL_MakeVectors( GetAbsAngles( ));
		pHurt->pev->punchangle.x = punchPitch;
		pHurt->pev->punchangle.z = punchRoll;
		pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_forward * forward
			+ gpGlobals->v_right * right + gpGlobals->v_up * up );
	}
}

void CAlienTor::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case TOR_AE_SLAM:
		SlamAttack();
		CSoundEnt::InsertSound( bits_SOUND_COMBAT, GetAbsOrigin(), NORMAL_GUN_VOLUME, 0.3f );
		break;
	case TOR_AE_SHOOT:
		// the animation waits until the burst is over
		m_flNextBurstShot = gpGlobals->time;
		pev->framerate = 0.001f;
		m_fSequenceFinished = FALSE;
		if( ++m_iShotsFired >= TOR_MAX_SHOTS )
		{
			m_iShotsFired = 0;
			m_flNextShoot = gpGlobals->time + 3.0f;
		}
		m_iFailedMelees = 0;
		break;
	case TOR_AE_SUMMON:
		if( m_flNextSummon < gpGlobals->time )
			StartSummon();
		break;
	case TOR_AE_STAFF_SWING:
		StaffHit( 5, 18, 200, 200, 200 );
		break;
	case TOR_AE_STAFF_STAB:
		StaffHit( 18, 0, 100, 0, 0 );
		break;
	case TOR_AE_STEP_LEFT:
		EmitSoundScript( "Tor.LeftFoot" );
		break;
	case TOR_AE_STEP_RIGHT:
		EmitSoundScript( "Tor.RightFoot" );
		break;
	default:
		CSquadMonster::HandleAnimEvent( pEvent );
		break;
	}
}

Schedule_t *CAlienTor::GetSchedule( void )
{
	if( HearsDanger( ))
		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
	return CSquadMonster::GetSchedule();
}

Schedule_t *CAlienTor::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_MELEE_ATTACK1:	return slTorSlam;
	case SCHED_MELEE_ATTACK2:	return slTorSwing;
	case SCHED_RANGE_ATTACK1:	return slTorShoot;
	case SCHED_RANGE_ATTACK2:	return slTorSummon;
	}
	return CSquadMonster::GetScheduleOfType( Type );
}

void CAlienTor::StartTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_MELEE_ATTACK2 )
		EmitSoundScript( "Tor.Attack" );
	CSquadMonster::StartTask( pTask );
}

void CAlienTor::ShootBurst( void )
{
	m_flNextBurstShot = gpGlobals->time + 0.05f;
	m_iBurstShots++;
	EmitSoundScript( "Tor.Shoot" );
	CSoundEnt::InsertSound( bits_SOUND_COMBAT, GetAbsOrigin(), NORMAL_GUN_VOLUME, 0.3f );

	Vector vecSrc, angles;
	GetAttachment( 0, vecSrc, angles );

	if( m_hEnemy != NULL )
	{
		const Vector vecDir = ( m_hEnemy->BodyTarget( GetAbsOrigin()) - vecSrc ).Normalize();
		TraceResult tr;
		UTIL_TraceLine( vecSrc, vecSrc + vecDir * TOR_SHOOT_RANGE, dont_ignore_monsters, edict(), &tr );

		const visual_default_t *beams[] = { &VISUAL_BEAM, &VISUAL_BEAM2 };
		for( const visual_default_t *look : beams )
		{
			const visual_t *visual = GetVisual( *look );
			CBeam *pBeam = CreateBeamFromVisual( visual );
			if( !pBeam )
				continue;
			pBeam->PointsInit( vecSrc, tr.vecEndPos );
			pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
			pBeam->LiveForTime( Visual_Pick( visual->life ));
		}

		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		if( pHit && pHit->pev->takedamage )
		{
			pHit->TakeDamage( pev, pev, GetSkillValue( "tor_energybeam" ), DMG_ENERGYBEAM );

			if( pHit->MyMonsterPointer() && ( pHit->pev->movetype == MOVETYPE_STEP || pHit->IsPlayer( )))
			{
				Vector velocity = pHit->GetAbsVelocity();
				velocity.z += FBitSet( pHit->pev->flags, FL_ONGROUND )
					? GetSkillValue( "tor_lift_speed_ground" ) : GetSkillValue( "tor_lift_speed" );
				pHit->SetAbsVelocity( velocity );
			}
		}
	}

	if( m_iBurstShots >= 3 )
	{
		// the shoot task goes on
		m_flNextBurstShot = 0;
		m_iBurstShots = 0;
		pev->framerate = 1.0f;
		m_fSequenceFinished = TRUE;
	}
}

void CAlienTor::MonsterThink( void )
{
	if( m_flNextBurstShot != 0 )
	{
		if( pev->deadflag != DEAD_NO || m_Activity != ACT_RANGE_ATTACK1 )
		{
			m_flNextBurstShot = 0;
			m_iBurstShots = 0;
		}
		else
		{
			pev->framerate = 0.001f;
			if( m_flNextBurstShot <= gpGlobals->time )
				ShootBurst();
		}
	}

	if( m_flSummonTime != 0 && m_flSummonTime <= gpGlobals->time )
		FinishSummon();

	CSquadMonster::MonsterThink();
}

BOOL CAlienTor::CheckRangeAttack1( float flDot, float flDist )
{
	const bool melee = flDist < TOR_MELEE_CHASE && m_iFailedMelees < 2;
	return !melee && flDist < TOR_SHOOT_RANGE && gpGlobals->time > m_flNextShoot;
}

BOOL CAlienTor::CheckRangeAttack2( float flDot, float flDist )
{
	if( m_flSummonTime != 0 || m_flNextSummon >= gpGlobals->time || m_flNextSummonCheck >= gpGlobals->time )
		return FALSE;
	if( CountChildren() >= TOR_MAX_CHILDREN )
		return FALSE;

	m_flNextSummonCheck = gpGlobals->time + ( HasConditions( bits_COND_ENEMY_OCCLUDED ) ? 0.5f : 1.0f );
	Vector pos;
	return GetSummonPos( pos );
}

// slams when the player or two other enemies are close
BOOL CAlienTor::CheckMeleeAttack1( float flDot, float flDist )
{
	if( m_flNextSlam > gpGlobals->time )
		return FALSE;

	int near = 0;
	CBaseEntity *pEntity = NULL;
	while(( pEntity = UTIL_FindEntityInSphere( pEntity, GetAbsOrigin(), TOR_SLAM_CHECK )) != NULL )
	{
		if( !pEntity->MyMonsterPointer() || !pEntity->IsAlive() || pEntity == this || IRelationship( pEntity ) < R_DL )
			continue;
		if( pEntity->IsPlayer() || ++near >= 2 )
			return TRUE;
	}
	return FALSE;
}

void CAlienTor::SlamAttack( void )
{
	m_flNextSlam = gpGlobals->time + RANDOM_FLOAT( 3.5f, 5.5f );

	CBaseEntity *pEntity = NULL;
	while(( pEntity = UTIL_FindEntityInSphere( pEntity, GetAbsOrigin(), TOR_SLAM_RADIUS )) != NULL )
	{
		if( !pEntity->MyMonsterPointer() || !pEntity->IsAlive() || pEntity == this || IRelationship( pEntity ) < R_DL )
			continue;

		const Vector delta = pEntity->GetAbsOrigin() - GetAbsOrigin();
		Vector push = delta.Normalize();
		push.z = 0;

		// the closer, the more upward
		const float launch = Q_max( 0.7f, 1.0f - (( delta.Length() - 64.0f ) * 0.5f / TOR_SLAM_RADIUS ));

		pEntity->SetAbsVelocity( pEntity->GetAbsVelocity() + Vector( 0, 0, 500.0f * launch )
			+ push * ( 700.0f * Q_max( 0.0f, 1.0f - launch )));
		if( pEntity->IsPlayer( ))
			pEntity->pev->punchangle.x = 10;
		pEntity->TakeDamage( pev, pev, GetSkillValue( "tor_sonicblast" ) * launch, DMG_SONIC );
	}

	EmitSoundScript( "Tor.Slam" );
	SendVisualWave( GetAbsOrigin(), ( TOR_SLAM_RADIUS + 50 ) / 0.3f, GetVisual( VISUAL_SLAM ));
}

int CAlienTor::CountChildren( void )
{
	int count = 0;
	for( EHANDLE &child : m_hChildren )
	{
		if( child != NULL && child->IsAlive( ))
			count++;
	}
	return count;
}

bool CAlienTor::Blocked( const Vector &mins, const Vector &maxs )
{
	CBaseEntity *list[2];
	return UTIL_EntitiesInBox( list, ARRAYSIZE( list ), mins, maxs, FL_CLIENT | FL_MONSTER ) != 0;
}

// a free place on a circle around the tor, above its head
bool CAlienTor::GetSummonPos( Vector &pos )
{
	const Vector start = GetAbsOrigin() + Vector( 0, 0, pev->maxs.z - pev->mins.z + 2.0f );

	for( int i = 0; i < 8; i++ )
	{
		const float angle = RANDOM_FLOAT( 0.0f, 2.0f * (float)M_PI );
		const Vector check = GetAbsOrigin() + Vector( cos( angle ) * TOR_SUMMON_DISTANCE, sin( angle ) * TOR_SUMMON_DISTANCE,
			start.z - GetAbsOrigin().z + 32.0f + RANDOM_FLOAT( 0.0f, TOR_SUMMON_HEIGHT ));

		TraceResult tr;
		UTIL_TraceHull( start, check, dont_ignore_monsters, large_hull, edict(), &tr );
		if( tr.fStartSolid || tr.flFraction < 0.5f )
			continue;

		// a bit inward so that it is not inside a wall
		pos = tr.vecEndPos - ( check - GetAbsOrigin()).Normalize() * 40.0f;

		const Vector mins = pos + Vector( -32, -32, 0 );
		const Vector maxs = pos + Vector( 32, 32, 64 );
		UTIL_TraceLine( mins, maxs, dont_ignore_monsters, NULL, &tr );
		if( tr.flFraction == 1.0f && !Blocked( mins, maxs ))
			return true;
	}
	return false;
}

void CAlienTor::StartSummon( void )
{
	if( !GetSummonPos( m_vecSummonPos ))
	{
		ALERT( at_aiconsole, "%s: no place to call a grunt\n", STRING( pev->classname ));
		return;
	}

	m_flNextSummon = gpGlobals->time + RANDOM_FLOAT( 5.0f, 10.0f );
	m_flSummonTime = gpGlobals->time + 2.0f;
	m_flSummonGiveUp = gpGlobals->time + 3.0f;
	EmitSoundScript( "Tor.Summon" );

	const Vector start = GetAbsOrigin() + Vector( 0, 0, ( pev->maxs.z - pev->mins.z ) * 0.75f );
	const visual_t *look = GetVisual( VISUAL_SUMMON_BEAM );
	for( int i = 0; i < 3; i++ )
	{
		CBeam *pBeam = CreateBeamFromVisual( look );
		if( !pBeam )
			continue;
		pBeam->PointsInit( start, m_vecSummonPos );
		pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
		pBeam->LiveForTime( Visual_Pick( look->life ));
	}

	RemoveSummon();
	CSprite *pPortal = CreateSpriteFromVisual( GetVisual( VISUAL_SUMMON_SPRITE ), m_vecSummonPos );
	m_hPortal = pPortal;
	EmitSoundScript( "Tor.SummonPortal" );
}

void CAlienTor::RemoveSummon( void )
{
	if( m_hPortal != NULL )
		UTIL_Remove( m_hPortal );
	m_hPortal = NULL;
}

void CAlienTor::FinishSummon( void )
{
	// waits a moment for the place to get free
	if( Blocked( m_vecSummonPos + Vector( -32, -32, 0 ), m_vecSummonPos + Vector( 32, 32, 64 )))
	{
		if( gpGlobals->time < m_flSummonGiveUp )
		{
			m_flSummonTime = gpGlobals->time + 0.5f;
			return;
		}
	}
	else if( pev->deadflag == DEAD_NO )
	{
		for( EHANDLE &slot : m_hChildren )
		{
			if( slot != NULL && slot->IsAlive( ))
				continue;

			CBaseEntity *pChild = CBaseEntity::Create( TOR_CHILD, m_vecSummonPos, GetAbsAngles(), NULL );
			if( pChild )
			{
				slot = pChild;
				CBaseMonster *pMonster = pChild->MyMonsterPointer();
				if( pMonster )
				{
					pMonster->m_iClass = m_iClass;
					if( m_hEnemy != NULL )
						pMonster->PushEnemy( m_hEnemy, m_vecEnemyLKP );
				}
				EmitSoundScript( "Tor.SummonSpawn" );
			}
			break;
		}
	}

	m_flSummonTime = 0;
	RemoveSummon();
}

void CAlienTor::Killed( entvars_t *pevAttacker, int iGib )
{
	m_flSummonTime = 0;
	m_flNextBurstShot = 0;
	RemoveSummon();
	CSquadMonster::Killed( pevAttacker, iGib );
}

void CAlienTor::UpdateOnRemove( void )
{
	RemoveSummon();
	CSquadMonster::UpdateOnRemove();
}
