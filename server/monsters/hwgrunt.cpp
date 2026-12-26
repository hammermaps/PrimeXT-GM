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
// The soldier with the minigun: once the barrels turn he keeps firing. Ported from halflife-featureful.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "hgrunt.h"
#include "entity_sounds.h"
#include "skill_values.h"
#include "soundent.h"

constexpr int HWGRUNT_CLIP = 100;
constexpr float HWGRUNT_FIRE_DISTANCE = 2048.0f;
constexpr float HWGRUNT_FIRE_MIN_DOT = -0.7f;	// follows the enemy that far once he fires

enum
{
	SCHED_HWGRUNT_SHOOT = LAST_GRUNT_SCHEDULE + 1,
	SCHED_HWGRUNT_SPINDOWN,
	SCHED_HWGRUNT_SUPPRESS,
};

enum
{
	TASK_HWGRUNT_SPINDOWN = LAST_GRUNT_TASK + 1,
	TASK_HWGRUNT_RELOAD,
};

static const sound_script_default_t SOUND_PAIN = { "HWGrunt.Pain", CHAN_VOICE,
	{ "hgrunt/gr_pain1.wav", "hgrunt/gr_pain2.wav", "hgrunt/gr_pain3.wav", "hgrunt/gr_pain4.wav", "hgrunt/gr_pain5.wav" } };
static const sound_script_default_t SOUND_DIE = { "HWGrunt.Die", CHAN_VOICE,
	{ "hgrunt/gr_die1.wav", "hgrunt/gr_die2.wav", "hgrunt/gr_die3.wav" } };
static const sound_script_default_t SOUND_SHOOT = { "HWGrunt.Shoot", CHAN_WEAPON,
	{ "hassault/hw_shoot2.wav", "hassault/hw_shoot3.wav" } };
static const sound_script_default_t SOUND_SPINUP = { "HWGrunt.Spinup", CHAN_WEAPON, { "hassault/hw_spinup.wav" } };
static const sound_script_default_t SOUND_SPINDOWN = { "HWGrunt.Spindown", CHAN_WEAPON, { "hassault/hw_spindown.wav" } };

class CHWGrunt : public CHGrunt
{
	DECLARE_CLASS( CHWGrunt, CHGrunt );
public:
	void PainSound( void ) override;
	void DeathSound( void ) override { EmitSoundScript( "HWGrunt.Die" ); }
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void SetActivity( Activity NewActivity ) override;
	BOOL CheckMeleeAttack1( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckRangeAttack1( float flDot, float flDist ) override;
	BOOL CheckRangeAttack2( float flDot, float flDist ) override { return FALSE; }
	void PrescheduleThink( void ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override
	{
		CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );	// no helmet
	}

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

protected:
	const char *DefaultModel( void ) override { return "models/hwgrunt.mdl"; }
	float DefaultHealth( void ) override { return GetSkillValue( "hwgrunt_health" ); }
	void AddDefaultWeapons( void ) override { AddWeapon( HGRUNT_9MMAR ); }	// no grenades
	void Equip( void ) override { m_cClipSize = m_cAmmoLoaded = HWGRUNT_CLIP; }
	void PrecacheSounds( void ) override;
	void DropGuns( bool gibbed ) override {}	// there is no minigun to pick up

private:
	bool CanKeepFiring( void );
	void Fire( void );

	bool	m_fFiring;	// the barrels turn
	float	m_flNextCryTime;
	int	m_iLink;	// not saved, precached
};

LINK_ENTITY_TO_CLASS( monster_hwgrunt, CHWGrunt );

BEGIN_DATADESC( CHWGrunt )
	DEFINE_FIELD( m_fFiring, FIELD_BOOLEAN ),
END_DATADESC()

static Task_t tlHWGruntStartFire[] =
{
	{ TASK_STOP_MOVING,			0.0f },
	{ TASK_SET_ACTIVITY,			(float)ACT_IDLE },
	{ TASK_HWGRUNT_RELOAD,			0.0f },
	{ TASK_PLAY_SEQUENCE_FACE_ENEMY,	(float)ACT_THREAT_DISPLAY },	// spins up
	{ TASK_SET_FAIL_SCHEDULE,		(float)SCHED_HWGRUNT_SPINDOWN },
	{ TASK_SET_SCHEDULE,			(float)SCHED_HWGRUNT_SHOOT },
};

static Task_t tlHWGruntFire[] =
{
	{ TASK_SET_FAIL_SCHEDULE,	(float)SCHED_HWGRUNT_SPINDOWN },
	{ TASK_FACE_ENEMY,		0.0f },
	{ TASK_GRUNT_CHECK_FIRE,	0.0f },
	{ TASK_RANGE_ATTACK1,		0.0f },
	{ TASK_SET_SCHEDULE,		(float)SCHED_HWGRUNT_SHOOT },
};

// goes on for a while after the enemy has hidden
static Task_t tlHWGruntSuppress[] =
{
	{ TASK_SET_FAIL_SCHEDULE,	(float)SCHED_HWGRUNT_SPINDOWN },
	{ TASK_FACE_ENEMY,		0.0f },
	{ TASK_GRUNT_CHECK_FIRE,	0.0f },
	{ TASK_RANGE_ATTACK1,		0.0f },
	{ TASK_GRUNT_CHECK_FIRE,	0.0f },
	{ TASK_RANGE_ATTACK1,		0.0f },
	{ TASK_GRUNT_CHECK_FIRE,	0.0f },
	{ TASK_RANGE_ATTACK1,		0.0f },
	{ TASK_SET_SCHEDULE,		(float)SCHED_HWGRUNT_SPINDOWN },
};

static Task_t tlHWGruntSpindown[] =
{
	{ TASK_HWGRUNT_SPINDOWN,	0.0f },
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE },
	{ TASK_HWGRUNT_RELOAD,		0.0f },
};

constexpr int HWGRUNT_INTERRUPTS = bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE | bits_COND_GRUNT_NOFIRE | bits_COND_HEAR_SOUND;

static Schedule_t slHWGruntStartFire[] =
{
	{ tlHWGruntStartFire, ARRAYSIZE( tlHWGruntStartFire ), HWGRUNT_INTERRUPTS, bits_SOUND_DANGER, "HWGrunt Start Fire" },
};

static Schedule_t slHWGruntFire[] =
{
	{ tlHWGruntFire, ARRAYSIZE( tlHWGruntFire ), HWGRUNT_INTERRUPTS | bits_COND_ENEMY_OCCLUDED | bits_COND_NO_AMMO_LOADED, bits_SOUND_DANGER, "HWGrunt Fire" },
};

static Schedule_t slHWGruntSuppress[] =
{
	{ tlHWGruntSuppress, ARRAYSIZE( tlHWGruntSuppress ), HWGRUNT_INTERRUPTS | bits_COND_NO_AMMO_LOADED, bits_SOUND_DANGER, "HWGrunt Suppress" },
};

static Schedule_t slHWGruntSpindown[] =
{
	{ tlHWGruntSpindown, ARRAYSIZE( tlHWGruntSpindown ), 0, 0, "HWGrunt Spindown" },
};

DEFINE_CUSTOM_SCHEDULES( CHWGrunt )
{
	slHWGruntStartFire,
	slHWGruntFire,
	slHWGruntSuppress,
	slHWGruntSpindown,
};

IMPLEMENT_CUSTOM_SCHEDULES( CHWGrunt, CHGrunt );

void CHWGrunt::PrecacheSounds( void )
{
	for( const sound_script_default_t *sound : { &SOUND_PAIN, &SOUND_DIE, &SOUND_SHOOT, &SOUND_SPINUP, &SOUND_SPINDOWN } )
		PrecacheSoundScript( *sound );
	m_iLink = PRECACHE_MODEL( "models/saw_link.mdl" );
}

void CHWGrunt::PainSound( void )
{
	if( gpGlobals->time < m_flNextCryTime )
		return;
	EmitSoundScript( "HWGrunt.Pain" );
	m_flNextCryTime = gpGlobals->time + 1.0f;
}

void CHWGrunt::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case 1:		// a pistol shot of the models of Sven Co-op, not supported
	case HGRUNT_AE_DROP_GUN:
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

// the model has its own activities, the names of the grunt's animations are missing
void CHWGrunt::SetActivity( Activity NewActivity )
{
	if( NewActivity == ACT_THREAT_DISPLAY )
		EmitSoundScript( "HWGrunt.Spinup" );
	CSquadMonster::SetActivity( NewActivity );
}

BOOL CHWGrunt::CheckRangeAttack1( float flDot, float flDist )
{
	if( HasConditions( bits_COND_ENEMY_OCCLUDED ) || flDist > HWGRUNT_FIRE_DISTANCE || flDot < 0.5f || !NoFriendlyFire( ))
		return FALSE;

	TraceResult tr;
	const Vector start = GetGunPosition();
	UTIL_TraceLine( start, m_hEnemy->BodyTarget( start ), ignore_monsters, ignore_glass, edict(), &tr );
	return tr.flFraction == 1.0f;
}

bool CHWGrunt::CanKeepFiring( void )
{
	if( m_hEnemy == NULL || !m_hEnemy->IsAlive() || m_cAmmoLoaded <= 0 )
		return false;
	if( HasConditions( bits_COND_HEAVY_DAMAGE | bits_COND_GRUNT_NOFIRE | bits_COND_NO_AMMO_LOADED ))
		return false;

	const Vector toEnemy = m_hEnemy->GetAbsOrigin() - GetAbsOrigin();
	UTIL_MakeVectors( GetAbsAngles( ));
	if( toEnemy.Length() > HWGRUNT_FIRE_DISTANCE || DotProduct( gpGlobals->v_forward, toEnemy.Normalize( )) < HWGRUNT_FIRE_MIN_DOT )
		return false;

	TraceResult tr;
	const Vector start = GetGunPosition();
	UTIL_TraceLine( start, m_hEnemy->BodyTarget( start ), ignore_monsters, ignore_glass, edict(), &tr );
	return tr.flFraction == 1.0f && NoFriendlyFire();
}

// one round at every think
void CHWGrunt::Fire( void )
{
	if( m_hEnemy == NULL || m_cAmmoLoaded <= 0 )
		return;

	EmitSoundScript( "HWGrunt.Shoot" );
	FireShot( { 1, VECTOR_CONE_6DEGREES, HWGRUNT_FIRE_DISTANCE, BULLET_PLAYER_556, 2, (int)GetSkillValue( "556_bullet" ), m_iLink, TE_BOUNCE_SHELL } );
}

void CHWGrunt::PrescheduleThink( void )
{
	// the animation on the rope is long: get off it as soon as the feet touch the ground
	if( pev->movetype == MOVETYPE_FLY && m_MonsterState != MONSTERSTATE_PRONE && FBitSet( pev->flags, FL_ONGROUND ))
		ClearSchedule();
	BaseClass::PrescheduleThink();
}

void CHWGrunt::StartTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_HWGRUNT_SPINDOWN:
	{
		m_fFiring = false;
		EmitSoundScript( "HWGrunt.Spindown" );
		const int sequence = LookupSequence( "spindown" );
		if( sequence < 0 )
		{
			TaskComplete();
			break;
		}
		pev->sequence = sequence;
		pev->frame = 0;
		ResetSequenceInfo();
		break;
	}
	case TASK_HWGRUNT_RELOAD:
		if( m_cAmmoLoaded >= m_cClipSize )
			TaskComplete();
		else
			m_flWaitFinished = gpGlobals->time + (float)( m_cClipSize - m_cAmmoLoaded ) / m_cClipSize;
		break;
	case TASK_RANGE_ATTACK1:
		m_fFiring = true;
		BaseClass::StartTask( pTask );
		break;
	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

void CHWGrunt::RunTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_HWGRUNT_SPINDOWN:
		if( m_fSequenceFinished )
			TaskComplete();
		break;
	case TASK_HWGRUNT_RELOAD:
		if( gpGlobals->time >= m_flWaitFinished )
		{
			m_cAmmoLoaded = m_cClipSize;
			ClearConditions( bits_COND_NO_AMMO_LOADED );
			TaskComplete();
		}
		break;
	case TASK_RANGE_ATTACK1:
		Fire();
		BaseClass::RunTask( pTask );
		break;
	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

Schedule_t *CHWGrunt::GetSchedule( void )
{
	// on the rope
	if( pev->movetype == MOVETYPE_FLY && m_MonsterState != MONSTERSTATE_PRONE )
		return BaseClass::GetSchedule();

	if( HearsDanger( ))
	{
		m_fFiring = false;
		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
	}

	if( m_fFiring )
	{
		if( m_MonsterState == MONSTERSTATE_COMBAT && !HasConditions( bits_COND_ENEMY_DEAD ))
		{
			if( HasConditions( bits_COND_ENEMY_OCCLUDED ))
			{
				m_fFiring = false;	// only once
				return GetScheduleOfType( SCHED_HWGRUNT_SUPPRESS );
			}
			if( CanKeepFiring( ))
				return GetScheduleOfType( SCHED_HWGRUNT_SHOOT );
		}
		return GetScheduleOfType( SCHED_HWGRUNT_SPINDOWN );
	}

	// none of the grunt's tactics: he walks up and fires
	return CSquadMonster::GetSchedule();
}

Schedule_t *CHWGrunt::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_RANGE_ATTACK1:
		return slHWGruntStartFire;
	case SCHED_HWGRUNT_SHOOT:
		return slHWGruntFire;
	case SCHED_HWGRUNT_SUPPRESS:
		return slHWGruntSuppress;
	case SCHED_HWGRUNT_SPINDOWN:
		return slHWGruntSpindown;
	case SCHED_GRUNT_REPEL:
	case SCHED_GRUNT_REPEL_ATTACK:	// cannot fire on the rope
		return BaseClass::GetScheduleOfType( SCHED_GRUNT_REPEL );
	case SCHED_GRUNT_REPEL_LAND:
		return BaseClass::GetScheduleOfType( SCHED_GRUNT_REPEL_LAND );
	}
	return CSquadMonster::GetScheduleOfType( Type );
}

class CHWGruntRepel : public CHGruntRepel
{
	DECLARE_CLASS( CHWGruntRepel, CHGruntRepel );
public:
	char *TrooperName( void ) override { return "monster_hwgrunt"; }
};

LINK_ENTITY_TO_CLASS( monster_hwgrunt_repel, CHWGruntRepel );
