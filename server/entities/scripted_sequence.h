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
***/

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"

#define SF_SCRIPT_WAITTILLSEEN			1
#define SF_SCRIPT_EXITAGITATED			2
#define SF_SCRIPT_REPEATABLE			4
#define SF_SCRIPT_LEAVECORPSE			8
//#define SF_SCRIPT_INTERPOLATE			16 // don't use, old bug
#define SF_SCRIPT_NOINTERRUPT			32
#define SF_SCRIPT_OVERRIDESTATE			64
#define SF_SCRIPT_NOSCRIPTMOVEMENT		128
#define SF_SCRIPT_FIXANIMTRANSITIONS	256
#define SF_SCRIPT_APPLYNEWANGLES		512
#define SF_SCRIPT_AUTOSEARCH			1024
#define SF_SCRIPT_TRY_ONCE			4096
#define SF_SCRIPT_DONT_RESET_HEAD		8192
#define SF_SCRIPT_FORCE_IDLE_LOOPING		16384
#define SF_SCRIPT_REMOVE_ON_INTERRUPTION	32768
#define SF_SCRIPT_DONT_DROP_TO_FLOOR		65536
#define SF_SCRIPT_ALLOW_STUCK			131072
#define SF_SCRIPT_ALLOW_UNNAMED_IDLE		262144
#define SF_SCRIPT_ALLOW_TAKEDAMAGE_TRIGGER	524288
#define SF_SCRIPT_RETRY_OUT_OF_PVS		1048576

// m_iFinishSchedule
#define SCRIPT_FINISHSCHED_DEFAULT	0
#define SCRIPT_FINISHSCHED_AMBUSH	1

#define SCRIPT_BREAK_CONDITIONS		(bits_COND_LIGHT_DAMAGE|bits_COND_HEAVY_DAMAGE)

// flags for CBaseMonster::CanPlaySequence, the key m_iPriority has them too
#define SS_INTERRUPT_IDLE		0
#define SS_INTERRUPT_ALERT		1
#define SS_INTERRUPT_ANYSTATE		2
#define SS_INTERRUPT_SCRIPTS		4

// values of the keys
enum	// m_fMoveTo
{
	SCRIPT_MOVE_NO = 0,
	SCRIPT_MOVE_WALK = 1,
	SCRIPT_MOVE_RUN = 2,
	SCRIPT_MOVE_INSTANT = 4,
	SCRIPT_MOVE_FACE = 5,
	SCRIPT_MOVE_TELEPORT = 7,	// move the monster when it begins the script
};

enum	// m_fTurnType
{
	SCRIPT_TURN_MATCH_ANGLE = 0,
	SCRIPT_TURN_FACE,
	SCRIPT_TURN_NO,
};

enum	// m_fAction
{
	SCRIPT_ACT_RANGE_ATTACK = 0,
	SCRIPT_ACT_RANGE_ATTACK2,
	SCRIPT_ACT_MELEE_ATTACK,
	SCRIPT_ACT_MELEE_ATTACK2,
	SCRIPT_ACT_SPECIAL_ATTACK,
	SCRIPT_ACT_SPECIAL_ATTACK2,
	SCRIPT_ACT_RELOAD,
	SCRIPT_ACT_JUMP,
	SCRIPT_ACT_COUNT,
};

enum	// m_requiredFollowerState
{
	SCRIPT_FOLLOWER_ANY = 0,
	SCRIPT_FOLLOWER_FOLLOWING,
	SCRIPT_FOLLOWER_NOT_FOLLOWING,
};

enum	// m_interruptionPolicy
{
	SCRIPT_INTERRUPTED_BY_DAMAGE = 0,
	SCRIPT_INTERRUPTED_BY_NOTHING,
	SCRIPT_INTERRUPTED_BY_DEATH,
};

enum	// m_searchPolicy
{
	SCRIPT_SEARCH_ALL = 0,
	SCRIPT_SEARCH_TARGETNAME,
	SCRIPT_SEARCH_CLASSNAME,
};

enum	// m_takeDamagePolicy
{
	SCRIPT_DAMAGE_DEFAULT = 0,
	SCRIPT_DAMAGE_NONE,
	SCRIPT_DAMAGE_NONLETHAL,
};

enum	// m_targetActivator
{
	SCRIPT_ACTIVATOR_DEFAULT = 0,
	SCRIPT_ACTIVATOR_SCRIPT,
	SCRIPT_ACTIVATOR_MONSTER,
	SCRIPT_ACTIVATOR_FORWARD,
};

class CCineMonster : public CBaseMonster
{
	DECLARE_CLASS( CCineMonster, CBaseMonster );
public:
	void Spawn( void );
	virtual void KeyValue( KeyValueData *pkvd );
	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual void Blocked( CBaseEntity *pOther );
	virtual void Touch( CBaseEntity *pOther );
	virtual int ObjectCaps( void ) { return (BaseClass :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION); }
	virtual void Activate( void );

	DECLARE_DATADESC();

	void CineThink( void );
	void Pain( void );
	void Die( void );
	void DelayStart( int state );
	BOOL FindEntity( void );
	bool TryFindAndPossessEntity( void );
	const char *WhyNotUsable( CBaseMonster *pMonster, int interruptFlags, bool checkRadius );
	bool IsUsable( CBaseMonster *pMonster, int interruptFlags, bool checkRadius );
	bool IsAction( void ) { return FClassnameIs( pev, "scripted_action" ) != FALSE; }
	bool IsAutoSearch( void ) const { return FStringNull( pev->targetname ) || FBitSet( pev->spawnflags, SF_SCRIPT_AUTOSEARCH ); }
	bool AimsAtTarget( void ) const;	// an attack has to hit the entity in m_iszAttack
	void FireOnAnimStart( CBaseMonster *pMonster );
	CBaseEntity *GetActivator( CBaseEntity *pMonster, CBaseEntity *pDefault );
	bool NeverInterrupted( void ) const { return FBitSet( pev->spawnflags, SF_SCRIPT_NOINTERRUPT ) || m_interruptionPolicy == SCRIPT_INTERRUPTED_BY_NOTHING; }
	bool CanInterruptByOthers( void ) { return m_interruptionPolicy != SCRIPT_INTERRUPTED_BY_DEATH && CanInterrupt(); }	// player and barnacles
	void OnMoveFail( void );
	bool MoveFailAttemptsExceeded( void ) const { return m_maxMoveFailAttempts > 0 && m_moveFailCount >= m_maxMoveFailAttempts; }
	virtual void PossessEntity( void );

	void ReleaseEntity( CBaseMonster *pEntity );
	void CancelScript( bool interrupted = false );
	virtual BOOL StartSequence( CBaseMonster *pTarget, int iszSeq, BOOL completeOnEmpty );
	virtual BOOL FCanOverrideState ( void );
	void SequenceDone ( CBaseMonster *pMonster );
	virtual void FixScriptMonsterSchedule( CBaseMonster *pMonster );
	BOOL CanInterrupt( void );
	virtual bool IsScriptedAI( void ) const { return false; }
	void AllowInterrupt( BOOL fAllow );
	int IgnoreConditions( void );
	void OnRemove( void );

	int	m_iszIdle;		// string index for idle animation
	int	m_iszPlay;		// string index for scripted animation
	int	m_iszEntity;	// entity that is wanted for this script
	int	m_fMoveTo;
	string_t	m_iszFireOnBegin; // entity to fire when the sequence _starts_.
	int	m_iFinishSchedule;
	float	m_flRadius;		// range to search
	float	m_flRepeat;	// repeat rate

	int m_iDelay;
	float m_startTime;

	int m_saved_movetype;
	int m_saved_solid;
	int m_saved_effects;
//	Vector m_vecOrigOrigin;
	BOOL m_interruptable;

	string_t	m_iszAttack;	// entity to turn to or to attack
	string_t	m_iszMoveTarget;	// entity to move to instead of the script
	string_t	m_iszFireOnAnimStart;
	string_t	m_iszFireOnPossessed;
	int	m_targetActivator;
	int	m_fTurnType;
	int	m_fAction;
	float	m_flMoveToRadius;
	int	m_requiredFollowerState;
	int	m_requiredState;
	int	m_applySearchRadius;	// the radius is also for names, not only for classes
	int	m_maxMoveFailAttempts;
	int	m_moveFailCount;
	int	m_iRepeats;
	int	m_iRepeatsLeft;
	float	m_fRepeatFrame;
	int	m_iPriority;
	int	m_interruptionPolicy;
	int	m_searchPolicy;
	int	m_takeDamagePolicy;
	float	m_initialSearchDelay;
	float	m_searchDelay;
	float	m_playFramerate;
	BOOL	m_firedOnAnimStart;
	bool	m_reported;	// not saved
};
