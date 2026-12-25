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

#include "scripted_sequence.h"
#include "animation.h"
#include "talkmonster.h"
#include "locus.h"

LINK_ENTITY_TO_CLASS( scripted_sequence, CCineMonster );
LINK_ENTITY_TO_CLASS( scripted_action, CCineMonster );	// from Spirit of Half-Life

BEGIN_DATADESC( CCineMonster )
	DEFINE_KEYFIELD( m_iszIdle, FIELD_STRING, "m_iszIdle" ),
	DEFINE_KEYFIELD( m_iszPlay, FIELD_STRING, "m_iszPlay" ),
	DEFINE_KEYFIELD( m_iszEntity, FIELD_STRING, "m_iszEntity" ),
	DEFINE_KEYFIELD( m_fMoveTo, FIELD_INTEGER, "m_fMoveTo" ),
	DEFINE_KEYFIELD( m_flRepeat, FIELD_FLOAT, "m_flRepeat" ),
	DEFINE_KEYFIELD( m_flRadius, FIELD_FLOAT, "m_flRadius" ),
	DEFINE_KEYFIELD( m_iszFireOnBegin, FIELD_STRING, "m_iszFireOnBegin" ),
	DEFINE_FIELD( m_iDelay, FIELD_INTEGER ),
	DEFINE_FIELD( m_startTime, FIELD_TIME ),

	DEFINE_FIELD( m_saved_movetype, FIELD_INTEGER ),
	DEFINE_FIELD( m_saved_solid, FIELD_INTEGER ),
	DEFINE_FIELD( m_saved_effects, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_iFinishSchedule, FIELD_INTEGER, "m_iFinishSchedule" ),
	DEFINE_FIELD( m_interruptable, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_iszAttack, FIELD_STRING, "m_iszAttack" ),
	DEFINE_KEYFIELD( m_iszMoveTarget, FIELD_STRING, "m_iszMoveTarget" ),
	DEFINE_KEYFIELD( m_iszFireOnAnimStart, FIELD_STRING, "m_iszFireOnAnimStart" ),
	DEFINE_KEYFIELD( m_iszFireOnPossessed, FIELD_STRING, "m_iszFireOnPossessed" ),
	DEFINE_KEYFIELD( m_targetActivator, FIELD_INTEGER, "m_targetActivator" ),
	DEFINE_KEYFIELD( m_fTurnType, FIELD_INTEGER, "m_fTurnType" ),
	DEFINE_KEYFIELD( m_fAction, FIELD_INTEGER, "m_fAction" ),
	DEFINE_KEYFIELD( m_flMoveToRadius, FIELD_FLOAT, "moveto_radius" ),
	DEFINE_KEYFIELD( m_requiredFollowerState, FIELD_INTEGER, "m_requiredFollowerState" ),
	DEFINE_KEYFIELD( m_requiredState, FIELD_INTEGER, "required_state" ),
	DEFINE_KEYFIELD( m_applySearchRadius, FIELD_INTEGER, "m_applySearchRadius" ),
	DEFINE_KEYFIELD( m_maxMoveFailAttempts, FIELD_INTEGER, "m_maxMoveFailAttempts" ),
	DEFINE_KEYFIELD( m_iRepeats, FIELD_INTEGER, "m_iRepeats" ),
	DEFINE_KEYFIELD( m_fRepeatFrame, FIELD_FLOAT, "m_fRepeatFrame" ),
	DEFINE_KEYFIELD( m_iPriority, FIELD_INTEGER, "m_iPriority" ),
	DEFINE_KEYFIELD( m_interruptionPolicy, FIELD_INTEGER, "m_interruptionPolicy" ),
	DEFINE_KEYFIELD( m_searchPolicy, FIELD_INTEGER, "m_searchPolicy" ),
	DEFINE_KEYFIELD( m_takeDamagePolicy, FIELD_INTEGER, "m_takeDamagePolicy" ),
	DEFINE_KEYFIELD( m_initialSearchDelay, FIELD_FLOAT, "initial_search_delay" ),
	DEFINE_KEYFIELD( m_searchDelay, FIELD_FLOAT, "search_delay" ),
	DEFINE_KEYFIELD( m_playFramerate, FIELD_FLOAT, "m_playFramerate" ),
	DEFINE_FIELD( m_moveFailCount, FIELD_INTEGER ),
	DEFINE_FIELD( m_iRepeatsLeft, FIELD_INTEGER ),
	DEFINE_FIELD( m_firedOnAnimStart, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( CineThink )
END_DATADESC()

/*
classname "scripted_sequence"
targetname "me" - there can be more than one with the same name, and they act in concert
target "the_entity_I_want_to_start_playing" or "class entity_classname" will pick the closest inactive scientist
play "name_of_sequence"
idle "name of idle sequence to play before starting"
donetrigger "whatever" - can be any other triggerable entity such as another sequence, train, door, or a special case like "die" or "remove"
moveto - if set the monster first moves to this nodes position
range # - only search this far to find the target
spawnflags - (stop if blocked, stop if player seen)
*/

//
// Cache user-entity-field values until spawn is called.
//
void CCineMonster :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "m_iszIdle"))
	{
		m_iszIdle = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszPlay"))
	{
		m_iszPlay = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszEntity"))
	{
		m_iszEntity = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_fMoveTo"))
	{
		m_fMoveTo = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_flRepeat"))
	{
		m_flRepeat = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_flRadius"))
	{
		m_flRadius = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iFinishSchedule"))
	{
		m_iFinishSchedule = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszFireOnBegin"))
	{
		m_iszFireOnBegin = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszAttack"))
	{
		m_iszAttack = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszMoveTarget"))
	{
		m_iszMoveTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszFireOnAnimStart"))
	{
		m_iszFireOnAnimStart = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszFireOnPossessed"))
	{
		m_iszFireOnPossessed = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_targetActivator"))
	{
		m_targetActivator = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_fTurnType"))
	{
		m_fTurnType = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_fAction"))
	{
		m_fAction = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "moveto_radius"))
	{
		m_flMoveToRadius = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_requiredFollowerState"))
	{
		m_requiredFollowerState = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "required_state"))
	{
		m_requiredState = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_applySearchRadius"))
	{
		m_applySearchRadius = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_maxMoveFailAttempts"))
	{
		m_maxMoveFailAttempts = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iRepeats"))
	{
		m_iRepeats = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_fRepeatFrame"))
	{
		m_fRepeatFrame = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iPriority"))
	{
		m_iPriority = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_interruptionPolicy"))
	{
		m_interruptionPolicy = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_searchPolicy"))
	{
		m_searchPolicy = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_takeDamagePolicy"))
	{
		m_takeDamagePolicy = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "initial_search_delay"))
	{
		m_initialSearchDelay = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "search_delay"))
	{
		m_searchDelay = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_playFramerate"))
	{
		m_playFramerate = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
	{
		BaseClass::KeyValue( pkvd );
	}
}

void CCineMonster :: Spawn( void )
{
	// pev->solid = SOLID_TRIGGER;
	// UTIL_SetSize(pev, Vector(-8, -8, -8), Vector(8, 8, 8));
	pev->solid = SOLID_NOT;

	m_iState = STATE_OFF;

	m_iRepeatsLeft = m_iRepeats;

	// if no targetname, start now
	if ( IsAutoSearch() || !FStringNull( m_iszIdle ) )
	{
		SetThink( &CCineMonster::CineThink );
		pev->nextthink = gpGlobals->time + ( m_initialSearchDelay > 0.0f ? m_initialSearchDelay : 1.0f );
		// Wait to be used?
		if ( !IsAutoSearch() || ( !FStringNull( m_iszIdle ) && FBitSet( pev->spawnflags, SF_SCRIPT_ALLOW_UNNAMED_IDLE )))
			m_startTime = gpGlobals->time + 1E6;
	}
	m_interruptable = !NeverInterrupted();
}

void CCineMonster :: OnRemove( void )
{
	// entity will be removed, cancel script playing
	CancelScript();

	// a monster that is not yet or no longer in the script state keeps a pointer to us
	CBaseEntity *pEntity = m_hTargetEnt;
	CBaseMonster *pMonster = pEntity ? pEntity->MyMonsterPointer() : NULL;
	if ( pMonster && pMonster->m_pCine == this )
		pMonster->CineCleanup();
}

//=========================================================
// FCanOverrideState - returns FALSE, scripted sequences 
// cannot possess entities regardless of state.
//=========================================================
BOOL CCineMonster :: FCanOverrideState( void )
{
	if ( pev->spawnflags & SF_SCRIPT_OVERRIDESTATE )
		return TRUE;
	return FALSE;
}

//
// CineStart
//
void CCineMonster :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( IsLockedByMaster( pActivator ))
		return;

	// do I already know who I should use
	CBaseEntity		*pEntity = m_hTargetEnt;
	CBaseMonster	*pTarget = NULL;

	if ( pEntity )
		pTarget = pEntity->MyMonsterPointer();

	if ( pTarget )
	{
		// am I already playing the script?
		if ( pTarget->m_scriptState == SCRIPT_PLAYING )
			return;

		m_startTime = gpGlobals->time + 0.05;
	}
	else
	{
		// if not, try finding them
		m_hActivator = pActivator;
		m_reported = false;
		if ( FBitSet( pev->spawnflags, SF_SCRIPT_TRY_ONCE ))
		{
			TryFindAndPossessEntity();
			return;
		}
		SetThink( &CCineMonster::CineThink );
		pev->nextthink = gpGlobals->time;
	}
}


// This doesn't really make sense since only MOVETYPE_PUSH get 'Blocked' events
void CCineMonster :: Blocked( CBaseEntity *pOther )
{

}

void CCineMonster :: Touch( CBaseEntity *pOther )
{
}

//
// ********** Cinematic DIE **********
//
void CCineMonster :: Die( void )
{
	SetThink( &CBaseEntity::SUB_Remove );
}

//
// ********** Cinematic PAIN **********
//
void CCineMonster :: Pain( void )
{

}

//
// ********** Cinematic Think **********
//

// NULL if the script can use the monster, otherwise the reason
const char *CCineMonster :: WhyNotUsable( CBaseMonster *pMonster, int interruptFlags, bool checkRadius )
{
	enum { STATE_ANY = 0, STATE_IDLE, STATE_COMBAT, STATE_ALERT, STATE_IDLE_OR_ALERT };

	if ( FCanOverrideState() )
		interruptFlags |= SS_INTERRUPT_ANYSTATE;
	if ( !pMonster )
		return "it is no monster";
	if ( !pMonster->CanPlaySequence( interruptFlags ))
		return "it is busy or dead";

	const MONSTERSTATE state = pMonster->m_MonsterState;
	const bool idle = state == MONSTERSTATE_IDLE;
	const bool alert = state == MONSTERSTATE_ALERT || state == MONSTERSTATE_HUNT;
	if (( m_requiredState == STATE_IDLE && !idle ) || ( m_requiredState == STATE_COMBAT && state != MONSTERSTATE_COMBAT )
		|| ( m_requiredState == STATE_ALERT && !alert ) || ( m_requiredState == STATE_IDLE_OR_ALERT && !idle && !alert ))
		return "its state doesn't match";

	if ( m_requiredFollowerState != SCRIPT_FOLLOWER_ANY )
	{
		CTalkMonster *pTalker = pMonster->MyTalkMonsterPointer();
		if ( pTalker && ( pTalker->IsFollowing() != FALSE ) != ( m_requiredFollowerState == SCRIPT_FOLLOWER_FOLLOWING ))
			return "it follows the player or doesn't, unlike required";
	}
	if ( checkRadius && ( GetAbsOrigin() - pMonster->GetAbsOrigin() ).Length() > m_flRadius )
		return "it is too far away";
	return NULL;
}

bool CCineMonster :: IsUsable( CBaseMonster *pMonster, int interruptFlags, bool checkRadius )
{
	const char *reason = WhyNotUsable( pMonster, interruptFlags, checkRadius );
	if ( !reason )
		return true;
	if ( !m_reported && !IsAutoSearch() )
	{
		ALERT( at_aiconsole, "%s \"%s\" can't use \"%s\": %s\n", GetClassname(), GetTargetname(), STRING( m_iszEntity ), reason );
		m_reported = true;
	}
	return false;
}

// find a viable entity
int CCineMonster :: FindEntity( void )
{
	CBaseEntity *pEntity = NULL;
	m_hTargetEnt = NULL;

	if ( FStrEq( STRING( m_iszEntity ), "!activator" ))
	{
		CBaseEntity *pActivator = m_hActivator;
		if ( pActivator && FBitSet( pActivator->pev->flags, FL_MONSTER ) && IsUsable( pActivator->MyMonsterPointer(), m_iPriority | SS_INTERRUPT_ALERT, m_applySearchRadius != 0 ))
			m_hTargetEnt = pActivator;
		return m_hTargetEnt != NULL;
	}

	if ( m_searchPolicy != SCRIPT_SEARCH_CLASSNAME )
	{
		while (( pEntity = UTIL_FindEntityByTargetname( pEntity, STRING( m_iszEntity ))) != NULL )
		{
			if ( FBitSet( pEntity->pev->flags, FL_MONSTER ) && IsUsable( pEntity->MyMonsterPointer(), m_iPriority | SS_INTERRUPT_ALERT, m_applySearchRadius != 0 ))
			{
				m_hTargetEnt = pEntity;
				return TRUE;
			}
		}
	}

	if ( m_searchPolicy != SCRIPT_SEARCH_TARGETNAME )
	{
		pEntity = NULL;
		while (( pEntity = UTIL_FindEntityInSphere( pEntity, GetAbsOrigin(), m_flRadius )) != NULL )
		{
			if ( FClassnameIs( pEntity->pev, STRING( m_iszEntity )) && FBitSet( pEntity->pev->flags, FL_MONSTER )
				&& IsUsable( pEntity->MyMonsterPointer(), m_iPriority, false ))
			{
				m_hTargetEnt = pEntity;
				return TRUE;
			}
		}
	}
	return FALSE;
}

// LRC: an attack of a scripted_action is precise if the monster turns to the target and didn't just walk to it
bool CCineMonster :: AimsAtTarget( void ) const
{
	if ( m_fTurnType != SCRIPT_TURN_FACE )
		return false;
	return m_fMoveTo == SCRIPT_MOVE_FACE || ( m_fMoveTo != SCRIPT_MOVE_NO && !FStrEq( STRING( m_iszAttack ), STRING( m_iszMoveTarget )));
}

CBaseEntity *CCineMonster :: GetActivator( CBaseEntity *pMonster, CBaseEntity *pDefault )
{
	switch ( m_targetActivator )
	{
	case SCRIPT_ACTIVATOR_SCRIPT: return this;
	case SCRIPT_ACTIVATOR_MONSTER: return pMonster;
	case SCRIPT_ACTIVATOR_FORWARD: return m_hActivator;
	default: return pDefault;
	}
}

void CCineMonster :: FireOnAnimStart( CBaseMonster *pMonster )
{
	if ( !m_firedOnAnimStart )
		UTIL_FireTargets( m_iszFireOnAnimStart, GetActivator( pMonster, this ), this, USE_TOGGLE, 0 );
	m_firedOnAnimStart = TRUE;
}

void CCineMonster :: OnMoveFail( void )
{
	if ( m_moveFailCount < m_maxMoveFailAttempts )
		m_moveFailCount++;
}

// make the entity enter a scripted sequence
void CCineMonster :: PossessEntity( void )
{
	CBaseEntity		*pEntity = m_hTargetEnt;
	CBaseMonster	*pTarget = NULL;
	if ( pEntity )
		pTarget = pEntity->MyMonsterPointer();

	if ( pTarget )
	{

		// FindEntity() checked that this script may take the monster from another one
		if ( pTarget->m_pCine )
			pTarget->m_pCine->CancelScript();

		pTarget->SetScriptedMoveGoal( this );
		pTarget->m_pCine = this;
		pTarget->m_hTargetEnt = this;

		if ( !FStringNull( m_iszAttack ))
		{
			// a name or the nearest one of a class
			CBaseEntity *pAim = UTIL_FindEntityByTargetname( NULL, STRING( m_iszAttack ), m_hActivator );
			CBaseEntity *pFound = NULL;
			while ( !pAim && ( pFound = UTIL_FindEntityInSphere( pFound, GetAbsOrigin(), m_flRadius )) != NULL )
			{
				if ( pFound != pTarget && FClassnameIs( pFound->pev, STRING( m_iszAttack )))
					pAim = pFound;
			}
			if ( pAim )
				pTarget->m_hTargetEnt = pAim;
			else
				ALERT( at_warning, "%s \"%s\": can't find \"%s\" to turn to\n", GetClassname(), GetTargetname(), STRING( m_iszAttack ));
		}
		if ( !FStringNull( m_iszMoveTarget ))
		{
			CBaseEntity *pGoal = UTIL_FindEntityByTargetname( NULL, STRING( m_iszMoveTarget ), m_hActivator );
			if ( pGoal )
				pTarget->SetScriptedMoveGoal( pGoal );
			else
				ALERT( at_warning, "%s \"%s\": can't find \"%s\" to move to\n", GetClassname(), GetTargetname(), STRING( m_iszMoveTarget ));
		}
		m_moveFailCount = 0;
		m_firedOnAnimStart = FALSE;

		m_saved_movetype = pTarget->pev->movetype;
		m_saved_solid = pTarget->pev->solid;
		m_saved_effects = pTarget->pev->effects;
		pTarget->pev->effects |= pev->effects;
		Vector vecTargetAngles;

		m_iState = STATE_ON; // LRC: assume we'll set it to 'on', unless proven otherwise...

		switch (m_fMoveTo)
		{
		case SCRIPT_MOVE_NO:
		case SCRIPT_MOVE_FACE:
			pTarget->m_scriptState = SCRIPT_WAIT; 
			break;

		case SCRIPT_MOVE_WALK:
			pTarget->m_scriptState = SCRIPT_WALK_TO_MARK; 
			m_iState = STATE_TURN_ON;
			DelayStart( 1 ); 
			break;

		case SCRIPT_MOVE_RUN:
			pTarget->m_scriptState = SCRIPT_RUN_TO_MARK; 
			m_iState = STATE_TURN_ON;
			DelayStart( 1 ); 
			break;

		case SCRIPT_MOVE_INSTANT:
			UTIL_SetOrigin( pTarget, GetAbsOrigin() );
			pTarget->pev->ideal_yaw = GetAbsAngles().y;
			pTarget->SetLocalAvelocity( g_vecZero );
			pTarget->SetLocalVelocity( g_vecZero );
			pTarget->pev->effects |= EF_NOINTERP;
			vecTargetAngles = pTarget->GetLocalAngles();
			vecTargetAngles.y = GetAbsAngles().y;
			pTarget->SetLocalAngles( vecTargetAngles );
			pTarget->m_scriptState = SCRIPT_WAIT;
			m_startTime = gpGlobals->time + 1E6;
			// UNDONE: Add a flag to do this so people can fixup physics after teleporting monsters
			if ( IsScriptedAI() )
				pTarget->pev->flags &= ~FL_ONGROUND;
			break;

		case SCRIPT_MOVE_TELEPORT:
			// the schedule moves the monster, see TASK_PLANT_ON_SCRIPT
			pTarget->m_scriptState = SCRIPT_WAIT;
			pTarget->pev->flags &= ~FL_ONGROUND;
			break;
		default:
			ALERT( at_error, "%s \"%s\": unknown value %d for m_fMoveTo\n", GetClassname(), GetTargetname(), m_fMoveTo );
			pTarget->m_scriptState = SCRIPT_WAIT;
			break;
		}
//		ALERT( at_aiconsole, "\"%s\" found and used (INT: %s)\n", STRING( pTarget->pev->targetname ), FBitSet(pev->spawnflags, SF_SCRIPT_NOINTERRUPT)?"No":"Yes" );

		pTarget->m_IdealMonsterState = MONSTERSTATE_SCRIPT;
		// a monster that has to walk or to teleport first shows the idle animation at its goal
		if ( m_iszIdle && ( m_fMoveTo == SCRIPT_MOVE_NO || m_fMoveTo == SCRIPT_MOVE_INSTANT ))
		{
			StartSequence( pTarget, m_iszIdle, FALSE );
			if (FStrEq( STRING(m_iszIdle), STRING(m_iszPlay)))
			{
				pTarget->pev->framerate = 0;
			}
		}
		UTIL_FireTargets( m_iszFireOnPossessed, GetActivator( pTarget, this ), this, USE_TOGGLE, 0 );
	}
}

void CCineMonster::AllowInterrupt( BOOL fAllow )
{
	if ( NeverInterrupted() )
		return;
	m_interruptable = fAllow;
}

BOOL CCineMonster::CanInterrupt( void )
{
	if ( !m_interruptable )
		return FALSE;

	CBaseEntity *pTarget = m_hTargetEnt;

	if ( pTarget != NULL && pTarget->pev->deadflag == DEAD_NO )
		return TRUE;

	return FALSE;
}

int	CCineMonster::IgnoreConditions( void )
{
	if ( CanInterrupt() )
		return 0;
	return SCRIPT_BREAK_CONDITIONS;
}

static bool IsScript( edict_t *pent )
{
	return FClassnameIs( pent, "scripted_sequence" ) || FClassnameIs( pent, "scripted_action" );
}

void ScriptEntityCancel( edict_t *pentCine, bool interrupted )
{
	// make sure they are a scripted_sequence
	if ( IsScript( pentCine ))
	{
		CCineMonster *pCineTarget = GetClassPtr((CCineMonster *)VARS(pentCine));
		// make sure they have a monster in mind for the script
		CBaseEntity		*pEntity = pCineTarget->m_hTargetEnt;
		CBaseMonster	*pTarget = NULL;
		if ( pEntity )
			pTarget = pEntity->MyMonsterPointer();

		pCineTarget->m_iState = STATE_OFF;
		
		if (pTarget)
		{
			// make sure their monster is actually playing a script
			if ( pTarget->m_MonsterState == MONSTERSTATE_SCRIPT || pTarget->m_IdealMonsterState == MONSTERSTATE_SCRIPT )
			{
				// tell them do die
				pTarget->m_scriptState = CCineMonster::SCRIPT_CLEANUP;
				// do it now
				pTarget->CineCleanup( );
				// LRC: another script that starts immediately has to be noticed
				pTarget->ClearSchedule( );
			}
		}
		if ( interrupted && FBitSet( pCineTarget->pev->spawnflags, SF_SCRIPT_REMOVE_ON_INTERRUPTION ))
		{
			pCineTarget->SetThink( &CBaseEntity::SUB_Remove );
			pCineTarget->pev->nextthink = gpGlobals->time;
		}
	}
}

// find all the cinematic entities with my targetname and stop them from playing
void CCineMonster :: CancelScript( bool interrupted )
{
	ALERT( at_aiconsole, "Cancelling script: %s\n", STRING(m_iszPlay) );
	
	if ( !pev->targetname )
	{
		ScriptEntityCancel( edict(), interrupted );
		return;
	}

	edict_t *pentCineTarget = FIND_ENTITY_BY_TARGETNAME(NULL, STRING(pev->targetname));

	while (!FNullEnt(pentCineTarget))
	{
		ScriptEntityCancel( pentCineTarget, interrupted );
		pentCineTarget = FIND_ENTITY_BY_TARGETNAME(pentCineTarget, STRING(pev->targetname));
	}
}

// find all the cinematic entities with my targetname and tell them to wait before starting
void CCineMonster :: DelayStart( int state )
{
	// without a name there is no group to wait for, and the search below finds nothing
	if ( FStringNull( pev->targetname ))
	{
		if ( !state )
		{
			m_iState = STATE_ON;
			UTIL_FireTargets( m_iszFireOnBegin, GetActivator( m_hTargetEnt, this ), this, USE_TOGGLE, 0 );
		}
		return;
	}

	edict_t *pentCine = FIND_ENTITY_BY_TARGETNAME(NULL, STRING(pev->targetname));

	while (!FNullEnt(pentCine))
	{
		if ( IsScript( pentCine ))
		{
			CCineMonster *pTarget = GetClassPtr((CCineMonster *)VARS(pentCine));
			if (state)
			{
				pTarget->m_iDelay++;
			}
			else
			{
				pTarget->m_iDelay--;
				if (pTarget->m_iDelay <= 0)
				{
					pTarget->m_iState = STATE_ON;
					UTIL_FireTargets( m_iszFireOnBegin, GetActivator( m_hTargetEnt, this ), this, USE_TOGGLE, 0);
					pTarget->m_startTime = gpGlobals->time + 0.05;
				}
			}
		}
		pentCine = FIND_ENTITY_BY_TARGETNAME(pentCine, STRING(pev->targetname));
	}
}

// Find an entity that I'm interested in and precache the sounds he'll need in the sequence.
void CCineMonster :: Activate( void )
{
	edict_t			*pentTarget;
	CBaseMonster	*pTarget;

	// The entity name could be a target name or a classname
	// Check the targetname
	pentTarget = FIND_ENTITY_BY_TARGETNAME(NULL, STRING(m_iszEntity));
	pTarget = NULL;

	while (!pTarget && !FNullEnt(pentTarget))
	{
		if ( FBitSet( VARS(pentTarget)->flags, FL_MONSTER ))
		{
			pTarget = GetMonsterPointer( pentTarget );
		}
		pentTarget = FIND_ENTITY_BY_TARGETNAME(pentTarget, STRING(m_iszEntity));
	}
	
	// If no entity with that targetname, check the classname
	if ( !pTarget )
	{
		pentTarget = FIND_ENTITY_BY_CLASSNAME(NULL, STRING(m_iszEntity));
		while (!pTarget && !FNullEnt(pentTarget))
		{
			pTarget = GetMonsterPointer( pentTarget );
			pentTarget = FIND_ENTITY_BY_TARGETNAME(pentTarget, STRING(m_iszEntity));
		}
	}
	// Found a compatible entity
	if ( pTarget )
	{
		void *pmodel;
		pmodel = GET_MODEL_PTR( pTarget->edict() );
		if ( pmodel )
		{
			// Look through the event list for stuff to precache
			SequencePrecache( pmodel, STRING( m_iszIdle ) );
			SequencePrecache( pmodel, STRING( m_iszPlay ) );
		}
	}
}

void CCineMonster :: CineThink( void )
{
	if ( IsLockedByMaster( m_hActivator ) || !TryFindAndPossessEntity() )
		pev->nextthink = gpGlobals->time + ( m_searchDelay > 0.0f ? m_searchDelay : 1.0f );
}

bool CCineMonster :: TryFindAndPossessEntity( void )
{
	if ( FindEntity() )
	{
		PossessEntity( );
		ALERT( at_aiconsole, "script \"%s\" using monster \"%s\"\n", STRING( pev->targetname ), STRING( m_iszEntity ) );
		return true;
	}

	CancelScript( );
	if ( !m_reported && !IsAutoSearch() )
	{
		ALERT( at_aiconsole, "script \"%s\" can't find monster \"%s\"\n", STRING( pev->targetname ), STRING( m_iszEntity ) );
		m_reported = true;
	}
	return false;
}

// lookup a sequence name and setup the target monster to play it
BOOL CCineMonster :: StartSequence( CBaseMonster *pTarget, int iszSeq, BOOL completeOnEmpty )
{
	if ( !iszSeq && completeOnEmpty )
	{
		SequenceDone( pTarget );
		return FALSE;
	}

	if ( m_iszPlay && iszSeq == m_iszPlay )
		FireOnAnimStart( pTarget );

	pTarget->pev->sequence = pTarget->LookupSequence( STRING( iszSeq ) );
	if (pTarget->pev->sequence == -1)
	{
		ALERT( at_error, "%s: unknown scripted sequence \"%s\"\n", STRING( pTarget->pev->targetname ), STRING( iszSeq) );
		pTarget->pev->sequence = 0;
		// return FALSE;
	}

#if 0
	char *s;
	if ( pev->spawnflags & SF_SCRIPT_NOINTERRUPT ) 
		s = "No";
	else
		s = "Yes";

	ALERT( at_console, "%s (%s): started \"%s\":INT:%s\n", STRING( pTarget->pev->targetname ), STRING( pTarget->pev->classname ), STRING( iszSeq), s );
#endif

	pTarget->pev->frame = 0;
	pTarget->ResetSequenceInfo( );
	if ( m_playFramerate != 0.0f && iszSeq == m_iszPlay )
		pTarget->pev->framerate = m_playFramerate;
	return TRUE;
}

//=========================================================
// SequenceDone - called when a scripted sequence animation
// sequence is done playing ( or when an AI Scripted Sequence
// doesn't supply an animation sequence to play ). Expects
// the CBaseMonster pointer to the monster that the sequence
// possesses. 
//=========================================================
void CCineMonster :: SequenceDone ( CBaseMonster *pMonster )
{
	//ALERT( at_aiconsole, "Sequence %s finished\n", STRING( m_pCine->m_iszPlay ) );
	m_iState = STATE_OFF; // we've finished.
	m_iRepeatsLeft = m_iRepeats;

	if ( !( pev->spawnflags & SF_SCRIPT_REPEATABLE ) )
	{
		SetThink( &CBaseEntity::SUB_Remove );
		pev->nextthink = gpGlobals->time + 0.1;
	}
	
	// This is done so that another sequence can take over the monster when triggered by the first
	
	pMonster->CineCleanup();

	FixScriptMonsterSchedule( pMonster );
	
	// This may cause a sequence to attempt to grab this guy NOW, so we have to clear him out
	// of the existing sequence
	SUB_UseTargets( GetActivator( pMonster, NULL ), USE_TOGGLE, 0 );
}

//=========================================================
// When a monster finishes a scripted sequence, we have to 
// fix up its state and schedule for it to return to a 
// normal AI monster. 
//
// Scripted sequences just dirty the Schedule and drop the
// monster in Idle State.
//=========================================================
void CCineMonster :: FixScriptMonsterSchedule( CBaseMonster *pMonster )
{
	if ( pMonster->m_IdealMonsterState != MONSTERSTATE_DEAD )
		pMonster->m_IdealMonsterState = MONSTERSTATE_IDLE;
	if ( m_iFinishSchedule == SCRIPT_FINISHSCHED_AMBUSH && pMonster->IsAlive() )
		pMonster->ChangeSchedule( pMonster->GetScheduleOfType( SCHED_AMBUSH ));
	else
		pMonster->ClearSchedule();
}
