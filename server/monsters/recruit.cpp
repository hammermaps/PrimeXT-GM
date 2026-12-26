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
// Recruit and drill sergeant of the boot camp in Opposing Force: they talk and run from fights, but have no weapon.
// Ported from halflife-featureful.

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"talkmonster.h"
#include	"schedule.h"
#include	"soundent.h"
#include	"entity_sounds.h"
#include	"defaultai.h"

// in the order of TALKGROUPNAMES
#define TRAINEE_GROUPS( p )	{ p "_ANSWER", p "_QUESTION", p "_IDLE", p "_STARE", p "_OK", p "_WAIT", p "_POK", \
	p "_STOP", p "_SCARED", p "_HELLO", p "_PHELLO", p "_PIDLE", p "_PQUEST", "!" p "_CUREA", "!" p "_CUREB", \
	"!" p "_CUREC", p "_SMELL", p "_WOUND", p "_MORTAL" }

static const char *const RECRUIT_GROUPS[TLK_CGROUPS] = TRAINEE_GROUPS( "RC" );
static const char *const DRILL_GROUPS[TLK_CGROUPS] = TRAINEE_GROUPS( "DR" );

class CRecruit : public CTalkMonster
{
	DECLARE_CLASS( CRecruit, CTalkMonster );
public:
	void Spawn( void );
	void Precache( void );
	void SetYawSpeed( void ) { pev->yaw_speed = ( m_Activity == ACT_RUN ) ? 90 : 70; }
	int ISoundMask( void )
	{
		return bits_SOUND_WORLD | bits_SOUND_COMBAT | bits_SOUND_CARCASS | bits_SOUND_MEAT |
			bits_SOUND_GARBAGE | bits_SOUND_DANGER | bits_SOUND_PLAYER;
	}
	int Classify( void ) { return m_iClass ? m_iClass : CLASS_PLAYER_ALLY_MILITARY; }
	void PainSound( void );
	void DeathSound( void );
	Schedule_t *GetSchedule( void );
	void StartTask( Task_t *pTask );

protected:
	virtual const char *Model( void ) { return "models/recruit.mdl"; }
	virtual const char *const *Groups( void ) { return RECRUIT_GROUPS; }
	virtual const char *Script( void ) { return "Recruit"; }
};

class CDrillSergeant : public CRecruit
{
protected:
	const char *Model( void ) { return "models/drill.mdl"; }
	const char *const *Groups( void ) { return DRILL_GROUPS; }
	const char *Script( void ) { return "DrillSergeant"; }
};

LINK_ENTITY_TO_CLASS( monster_recruit, CRecruit );
LINK_ENTITY_TO_CLASS( monster_drillsergeant, CDrillSergeant );

static const sound_script_default_t SOUND_RECRUIT_PAIN = { "Recruit.Pain", CHAN_VOICE,
	{ "barney/ba_pain1.wav", "barney/ba_pain2.wav", "barney/ba_pain3.wav" } };
static const sound_script_default_t SOUND_RECRUIT_DIE = { "Recruit.Die", CHAN_VOICE,
	{ "barney/ba_die1.wav", "barney/ba_die2.wav", "barney/ba_die3.wav" } };
static const sound_script_default_t SOUND_DRILL_PAIN = { "DrillSergeant.Pain", CHAN_VOICE,
	{ "barney/ba_pain1.wav", "barney/ba_pain2.wav", "barney/ba_pain3.wav" } };
static const sound_script_default_t SOUND_DRILL_DIE = { "DrillSergeant.Die", CHAN_VOICE,
	{ "barney/ba_die1.wav", "barney/ba_die2.wav", "barney/ba_die3.wav" } };

void CRecruit::Precache( void )
{
	if( !pev->model )
		pev->model = MAKE_STRING( Model( ));
	PRECACHE_MODEL( (char *)STRING( pev->model ));

	PrecacheSoundScript( SOUND_RECRUIT_PAIN );
	PrecacheSoundScript( SOUND_RECRUIT_DIE );
	PrecacheSoundScript( SOUND_DRILL_PAIN );
	PrecacheSoundScript( SOUND_DRILL_DIE );

	TalkInit();
	if( !m_iszSpeakAs )	// the own voice; "speak_as" replaces it
	{
		for( int i = 0; i < TLK_CGROUPS; i++ )
			m_szGrp[i] = Groups()[i];
	}
	CTalkMonster::Precache();
}

void CRecruit::Spawn( void )
{
	Precache();

	SET_MODEL( ENT( pev ), STRING( pev->model ));
	UTIL_SetSize( pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_RED;
	if( !pev->health )
		pev->health = GetSkillValue( "barney_health" );
	pev->view_ofs = Vector( 0, 0, 50 );
	m_flFieldOfView = VIEW_FIELD_WIDE;	// to notice the player and greet them
	m_MonsterState = MONSTERSTATE_NONE;
	m_afCapability = bits_CAP_HEAR | bits_CAP_TURN_HEAD | bits_CAP_DOORS_GROUP;

	MonsterInit();
}

void CRecruit::PainSound( void )
{
	char name[32];
	snprintf( name, sizeof( name ), "%s.Pain", Script( ));
	EmitSoundScript( name, GetVoice( ));
}

void CRecruit::DeathSound( void )
{
	char name[32];
	snprintf( name, sizeof( name ), "%s.Die", Script( ));
	EmitSoundScript( name, GetVoice( ));
}

Schedule_t *CRecruit::GetSchedule( void )
{
	if( HasConditions( bits_COND_HEAR_SOUND ))
	{
		CSound *sound = PBestSound();

		if( sound && ( sound->m_iType & bits_SOUND_DANGER ))
			return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
	}

	if( m_MonsterState == MONSTERSTATE_COMBAT )
	{
		if( HasConditions( bits_COND_ENEMY_DEAD ))
			return CBaseMonster::GetSchedule();

		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
	}

	return CTalkMonster::GetSchedule();
}

// Without a weapon there is nothing to hold: if no cover is found, simply run away from the enemy.
void CRecruit::StartTask( Task_t *pTask )
{
	CTalkMonster::StartTask( pTask );

	if( pTask->iTask != TASK_FIND_COVER_FROM_ENEMY || !HasConditions( bits_COND_TASK_FAILED ) || m_hEnemy == NULL )
		return;

	Vector away = GetAbsOrigin() - m_hEnemy->GetAbsOrigin();
	const float yaw = UTIL_VecToYaw( away );
	static const float turns[] = { 0.0f, 45.0f, -45.0f, 90.0f, -90.0f };

	for( float distance = 384.0f; distance >= 96.0f; distance *= 0.5f )
	{
		for( float turn : turns )
		{
			UTIL_MakeVectors( Vector( 0, yaw + turn, 0 ));

			if( MoveToLocation( ACT_RUN, 0, GetAbsOrigin() + gpGlobals->v_forward * distance ))
			{
				ClearConditions( bits_COND_TASK_FAILED );
				TaskComplete();
				return;
			}
		}
	}
}
