/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/
//=========================================================
// hgrunt
//=========================================================

//=========================================================
// Hit groups!	
//=========================================================
/*

  1 - Head
  2 - Stomach
  3 - Gun

*/

#pragma once

#include	"extdll.h"
#include	"plane.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"animation.h"
#include	"squadmonster.h"
#include	"weapons.h"
#include	"talkmonster.h"
#include	"soundent.h"
#include	"effects.h"
#include	"customentity.h"
#include	"ggrenade.h"

extern int g_fGruntQuestion;				// true if an idle grunt asked a question. Cleared when someone answers.

//=========================================================
// monster-specific DEFINE's
//=========================================================
#define GRUNT_CLIP_SIZE					36 // how many bullets in a clip? - NOTE: 3 round burst sound, so keep as 3 * x!
#define GRUNT_VOL						0.35		// volume of grunt sounds
#define GRUNT_ATTN						ATTN_NORM	// attenutation of grunt sentences
#define HGRUNT_LIMP_HEALTH				20
#define HGRUNT_DMG_HEADSHOT				( DMG_BULLET | DMG_CLUB )	// damage types that can kill a grunt with a single headshot.
#define HGRUNT_NUM_HEADS				2 // how many grunt heads are there? 
#define HGRUNT_MINIMUM_HEADSHOT_DAMAGE	15 // must do at least this much damage in one shot to head to score a headshot kill
#define HGRUNT_SENTENCE_VOLUME			(float)0.35 // volume of grunt sentences

#define HGRUNT_9MMAR			1
#define HGRUNT_HANDGRENADE			2
#define HGRUNT_GRENADELAUNCHER		3
#define HGRUNT_SHOTGUN			4

#define HEAD_GROUP					1
#define HEAD_GRUNT					0
#define HEAD_COMMANDER				1
#define HEAD_SHOTGUN				2
#define HEAD_M203					3
#define GUN_GROUP					2
#define GUN_MP5						0
#define GUN_SHOTGUN					1
#define GUN_NONE					2

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define		HGRUNT_AE_RELOAD		( 2 )
#define		HGRUNT_AE_KICK			( 3 )
#define		HGRUNT_AE_BURST1		( 4 )
#define		HGRUNT_AE_BURST2		( 5 ) 
#define		HGRUNT_AE_BURST3		( 6 ) 
#define		HGRUNT_AE_GREN_TOSS		( 7 )
#define		HGRUNT_AE_GREN_LAUNCH	( 8 )
#define		HGRUNT_AE_GREN_DROP		( 9 )
#define		HGRUNT_AE_CAUGHT_ENEMY	( 10) // grunt established sight with an enemy (player only) that had previously eluded the squad.
#define		HGRUNT_AE_DROP_GUN		( 11) // grunt (probably dead) is dropping his mp5.

//=========================================================
// monster-specific schedule types
//=========================================================
enum
{
	SCHED_GRUNT_SUPPRESS = LAST_TALKMONSTER_SCHEDULE + 1,
	SCHED_GRUNT_ESTABLISH_LINE_OF_FIRE,// move to a location to set up an attack against the enemy. (usually when a friendly is in the way).
	SCHED_GRUNT_COVER_AND_RELOAD,
	SCHED_GRUNT_SWEEP,
	SCHED_GRUNT_FOUND_ENEMY,
	SCHED_GRUNT_REPEL,
	SCHED_GRUNT_REPEL_ATTACK,
	SCHED_GRUNT_REPEL_LAND,
	SCHED_GRUNT_WAIT_FACE_ENEMY,
	SCHED_GRUNT_TAKECOVER_FAILED,// special schedule type that forces analysis of conditions and picks the best possible schedule to recover from this type of failure.
	SCHED_GRUNT_ELOF_FAIL,

	LAST_GRUNT_SCHEDULE
};

//=========================================================
// monster-specific tasks
//=========================================================
enum 
{
	TASK_GRUNT_FACE_TOSS_DIR = LAST_TALKMONSTER_TASK + 1,
	TASK_GRUNT_SPEAK_SENTENCE,
	TASK_GRUNT_CHECK_FIRE,

	LAST_GRUNT_TASK
};

//=========================================================
// monster-specific conditions
//=========================================================
#define bits_COND_GRUNT_NOFIRE	( bits_COND_SPECIAL3 )	// the others are used by the talk monster

// The base class is there for the allied soldiers, who also talk and follow the player. Enemies skip what it does.
class CHGrunt : public CTalkMonster
{
	DECLARE_CLASS( CHGrunt, CTalkMonster );
public:
	CTalkMonster *MyTalkMonsterPointer( void ) override { return NULL; }
	void KeyValue( KeyValueData *pkvd ) override;
	bool IsUsefulFor( CBasePlayer *pPlayer ) override { return false; }
	void Touch( CBaseEntity *pOther ) override { CSquadMonster::Touch( pOther ); }
	void Killed( entvars_t *pevAttacker, int iGib ) override { CSquadMonster::Killed( pevAttacker, iGib ); }
	void StopFollowing( BOOL clearSchedule ) override {}
	int CanPlaySentence( BOOL fDisregardState ) override { return CSquadMonster::CanPlaySentence( fDisregardState ); }
	void PlaySentence( const char *pszSentence, float duration, float volume, float attenuation ) override
	{
		CSquadMonster::PlaySentence( pszSentence, duration, volume, attenuation );
	}
	void PlayScriptedSentence( const char *pszSentence, float duration, float volume, float attenuation, BOOL bConcurrent, CBaseEntity *pListener ) override
	{
		CSquadMonster::PlayScriptedSentence( pszSentence, duration, volume, attenuation, bConcurrent, pListener );
	}

	bool IsDisplaceable( void ) const override { return true; }
	void Spawn( void );
	void Precache( void );
	void SetYawSpeed ( void );
	int  Classify ( void );
	int ISoundMask ( void );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	BOOL FCanCheckAttacks ( void );
	BOOL CheckMeleeAttack1 ( float flDot, float flDist );
	BOOL CheckRangeAttack1 ( float flDot, float flDist );
	BOOL CheckRangeAttack2 ( float flDot, float flDist );
	void CheckAmmo ( void );
	void SetActivity ( Activity NewActivity );
	void StartTask ( Task_t *pTask );
	void RunTask ( Task_t *pTask );
	void DeathSound( void );
	void PainSound( void );
	void IdleSound ( void );
	Vector GetGunPosition( void );
	virtual void Shoot ( void );
	virtual void Shotgun ( void );
	void PrescheduleThink ( void );
	void GibMonster( void );
	void SpeakSentence( void );
	
	virtual CBaseEntity *Kick( void );
	Schedule_t *GetSchedule( void );
	Schedule_t *GetScheduleOfType ( int Type );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );

	int IRelationship ( CBaseEntity *pTarget );

	virtual BOOL FOkToSpeak( void );
	void JustSpoke( void );

	CUSTOM_SCHEDULES;
	DECLARE_DATADESC();

protected:
	// What differs for the soldiers that are derived from the grunt. DefaultModel is also used when the map has no model.
	enum Sound { SOUND_OF_RELOAD, SOUND_OF_BURST, SOUND_OF_LAUNCHER, SOUND_OF_SHOT };

	virtual const char *DefaultModel( void ) { return "models/hgrunt.mdl"; }
	virtual float DefaultHealth( void );
	virtual float GrenadeSpeed( void );
	virtual float KickDamage( void );
	virtual void SetHull( void );
	virtual void AddDefaultWeapons( void );	// without the key "weapons", or with 0
	virtual void Equip( void );			// clip and bodies of the model, for the weapons it has
	virtual void PrecacheSounds( void );
	virtual const char *SoundName( Sound sound );
	virtual const char *SentenceGroup( int sentence );	// NULL is silent
	virtual int &Question( void );			// sentence that waits for the answer of another one: 1 check, 2 question
	virtual const char *ShootSequence( void );
	virtual Schedule_t *RangeAttackSchedule( void );
	virtual void DropGuns( bool gibbed );
	virtual const char *GunToDrop( void );
	virtual bool HasGun( void ) { return GetBodygroup( GUN_GROUP ) != GUN_NONE; }	// in its hands
	virtual void HideGun( void ) { SetBodygroup( GUN_GROUP, GUN_NONE ); }
	virtual void GrenadeThrown( bool launched );	// sets the time of the next one

	struct shot_t
	{
		int count;
		Vector spread;
		float distance;
		int bullet;		// BULLET_*
		int tracerFreq, damage;	// damage 0 is the usual one of the bullet
		int shell, shellSound;	// model and TE_BOUNCE_*
	};
	void FireShot( const shot_t &shot );	// one shot at the enemy

	void Speak( int sentence );

public:
	// checking the feasibility of a grenade toss is kind of costly, so we do it every couple of seconds,
	// not every server frame.
	float m_flNextGrenadeCheck;
	float m_flNextPainTime;
	float m_flLastEnemySightTime;

	Vector	m_vecTossVelocity;

	BOOL	m_fThrowGrenade;
	BOOL	m_fStanding;
	bool	m_fStandingGround;	// shoots from its place until the enemy is this close
	float	m_flStandGroundRange;
	BOOL	m_fFirstEncounter;// only put on the handsign show in the squad's first encounter.
	int	m_cClipSize;

	int	m_iBrassShell;
	int	m_iShotgunShell;
	int	m_iSentence;

};

enum
{
	HGRUNT_SENT_NONE = -1,
	HGRUNT_SENT_GREN = 0,
	HGRUNT_SENT_ALERT,
	HGRUNT_SENT_MONSTER,
	HGRUNT_SENT_COVER,
	HGRUNT_SENT_THROW,
	HGRUNT_SENT_CHARGE,
	HGRUNT_SENT_TAUNT,
	HGRUNT_SENT_CHECK,
	HGRUNT_SENT_QUEST,
	HGRUNT_SENT_IDLE,
	HGRUNT_SENT_CLEAR,
	HGRUNT_SENT_ANSWER,
};

//=========================================================
// CHGruntRepel - when triggered, spawns a monster_human_grunt
// repelling down a line.
//=========================================================

class CHGruntRepel : public CBaseMonster
{
	DECLARE_CLASS( CHGruntRepel, CBaseMonster );
public:
	void Spawn( void );
	void Precache( void );
	void Use ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual char *TrooperName( void ) { return "monster_human_grunt"; }
	virtual void ConfigureTrooper( CBaseMonster *pTrooper ) {}	// before its spawn
	virtual void PrepareTrooper( CBaseMonster *pTrooper ) {}	// after its spawn
	void KeyValue( KeyValueData *pkvd ) override;
	int m_iSpriteTexture;	// Don't save, precache

	DECLARE_DATADESC();

private:
	string_t m_iszTrooperName;	// targetname of the soldier
};
