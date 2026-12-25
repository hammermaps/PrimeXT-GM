/*
trigger_skill_test.cpp - asks for the difficulty of the game
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "skill.h"
#include "value_operation.h"

class CTriggerSkillTest : public CPointEntity
{
	DECLARE_CLASS( CTriggerSkillTest, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	STATE GetState( void ) override { return logic::Compare<int>( g_iSkillLevel, pev->button, pev->impulse ) ? STATE_ON : STATE_OFF; }
	bool CalcRatio( CBaseEntity *locus, float *result ) override { *result = g_iSkillLevel; return true; }

	DECLARE_DATADESC();

private:
	string_t	m_onSkill[3] = {};
};

LINK_ENTITY_TO_CLASS( trigger_skill_test, CTriggerSkillTest );

BEGIN_DATADESC( CTriggerSkillTest )
	DEFINE_AUTO_ARRAY( m_onSkill, FIELD_STRING ),
END_DATADESC()

void CTriggerSkillTest::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "testtype" ))
		pev->impulse = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "comparand" ))
		pev->button = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "target_on_fail" ))
		pev->message = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trigger_on_easy" ))
		m_onSkill[0] = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trigger_on_medium" ))
		m_onSkill[1] = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "trigger_on_hard" ))
		m_onSkill[2] = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerSkillTest::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	UTIL_FireTargets( GetState() == STATE_ON ? pev->target : pev->message, pActivator, this, USE_TOGGLE );
	if( g_iSkillLevel >= SKILL_EASY && g_iSkillLevel <= SKILL_HARD )
		UTIL_FireTargets( m_onSkill[g_iSkillLevel - SKILL_EASY], pActivator, this, USE_TOGGLE );
}
