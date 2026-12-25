/*
multi_trigger.cpp - multi_manager with numbered keys, so that editors can show its connections
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "multi_manager.h"
#include <algorithm>

class CMultiTrigger : public CMultiManager
{
	DECLARE_CLASS( CMultiTrigger, CMultiManager );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Spawn( void ) override;
};

LINK_ENTITY_TO_CLASS( multi_trigger, CMultiTrigger );

// the delays are the time after the target before
class CMultiSequence : public CMultiTrigger
{
	DECLARE_CLASS( CMultiSequence, CMultiTrigger );
public:
	void Spawn( void ) override;
};

LINK_ENTITY_TO_CLASS( multi_sequence, CMultiSequence );

void CMultiTrigger::KeyValue( KeyValueData *pkvd )
{
	const bool target = !Q_strncmp( pkvd->szKeyName, "target", 6 ) && isdigit( (byte)pkvd->szKeyName[6] );
	const bool delay = !Q_strncmp( pkvd->szKeyName, "delay", 5 ) && isdigit( (byte)pkvd->szKeyName[5] );

	if( !target && !delay )
	{
		// other keys are not targets like in multi_manager
		if( FStrEq( pkvd->szKeyName, "delay" ) || FStrEq( pkvd->szKeyName, "master" ) || FStrEq( pkvd->szKeyName, "parent" ) || FStrEq( pkvd->szKeyName, "movewith" ))
			BaseClass::KeyValue( pkvd );
		else
			CBaseDelay::KeyValue( pkvd );
		return;
	}

	const int number = Q_atoi( pkvd->szKeyName + ( target ? 6 : 5 ));
	pkvd->fHandled = TRUE;

	if( number < 1 || number > MAX_MULTI_TARGETS )
		ALERT( at_error, "%s \"%s\": the key %s is not between 1 and %d\n", GetClassname(), GetTargetname(), pkvd->szKeyName, MAX_MULTI_TARGETS );
	else if( target )
		m_iTargetName[number - 1] = ALLOC_STRING( pkvd->szValue );
	else
		m_flTargetDelay[number - 1] = ReadDelay( pkvd->szValue, m_iTargetUse[number - 1] );
}

void CMultiTrigger::Spawn( void )
{
	// numbers can be left out
	m_cTargets = 0;
	for( int i = 0; i < MAX_MULTI_TARGETS; i++ )
	{
		if( FStringNull( m_iTargetName[i] ))
			continue;
		m_iTargetName[m_cTargets] = m_iTargetName[i];
		m_flTargetDelay[m_cTargets] = m_flTargetDelay[i];
		m_iTargetUse[m_cTargets] = m_iTargetUse[i];
		m_cTargets++;
	}

	BaseClass::Spawn();

	// from now on it is a multi_manager, also for multisource and in saved games
	pev->classname = MAKE_STRING( "multi_manager" );
}

void CMultiSequence::Spawn( void )
{
	float time = 0.0f;
	for( int i = 0; i < MAX_MULTI_TARGETS; i++ )
	{
		if( !FStringNull( m_iTargetName[i] ))
			m_flTargetDelay[i] = time += std::max( m_flTargetDelay[i], 0.0f );
	}

	BaseClass::Spawn();
}
