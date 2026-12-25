/*
trigger_configure_monster.cpp - changes flags and keys of a living monster
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "key_reader.h"
#include "talkmonster.h"

// In all keys 0 changes nothing.
class CTriggerConfigureMonster : public CPointEntity
{
	DECLARE_CLASS( CTriggerConfigureMonster, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	void Configure( CBaseMonster *pMonster );

	int	m_gag = 0;	// 1 sets a flag, -1 clears it
	int	m_monsterClip = 0;
	int	m_prisoner = 0;
	int	m_predisaster = 0;
	int	m_dontDropGun = 0;
	int	m_class = 0;	// -2 resets
	int	m_bloodColor = 0;
	int	m_triggerCondition = 0;	// -1 resets
	int	m_provoked = 0;
	string_t	m_iszTriggerTarget = iStringNull;	// "null" removes it
	string_t	m_iszUse = iStringNull;
	string_t	m_iszUnUse = iStringNull;
	string_t	m_iszDecline = iStringNull;
};

LINK_ENTITY_TO_CLASS( trigger_configure_monster, CTriggerConfigureMonster );

BEGIN_DATADESC( CTriggerConfigureMonster )
	DEFINE_KEYFIELD( m_gag, FIELD_INTEGER, "gag_flag" ),
	DEFINE_KEYFIELD( m_monsterClip, FIELD_INTEGER, "monsterclip_flag" ),
	DEFINE_KEYFIELD( m_prisoner, FIELD_INTEGER, "prisoner_flag" ),
	DEFINE_KEYFIELD( m_predisaster, FIELD_INTEGER, "predisaster_flag" ),
	DEFINE_KEYFIELD( m_dontDropGun, FIELD_INTEGER, "dont_drop_gun_flag" ),
	DEFINE_KEYFIELD( m_class, FIELD_INTEGER, "classify" ),
	DEFINE_KEYFIELD( m_bloodColor, FIELD_INTEGER, "bloodcolor" ),
	DEFINE_KEYFIELD( m_triggerCondition, FIELD_INTEGER, "TriggerCondition" ),
	DEFINE_KEYFIELD( m_provoked, FIELD_INTEGER, "provoked_state" ),
	DEFINE_KEYFIELD( m_iszTriggerTarget, FIELD_STRING, "TriggerTarget" ),
	DEFINE_KEYFIELD( m_iszUse, FIELD_STRING, "UseSentence" ),
	DEFINE_KEYFIELD( m_iszUnUse, FIELD_STRING, "UnUseSentence" ),
	DEFINE_KEYFIELD( m_iszDecline, FIELD_STRING, "RefusalSentence" ),
END_DATADESC()

void CTriggerConfigureMonster::KeyValue( KeyValueData *pkvd )
{
	if ( !ReadKey( pkvd, "gag_flag", m_gag ) && !ReadKey( pkvd, "monsterclip_flag", m_monsterClip )
		&& !ReadKey( pkvd, "prisoner_flag", m_prisoner ) && !ReadKey( pkvd, "predisaster_flag", m_predisaster )
		&& !ReadKey( pkvd, "dont_drop_gun_flag", m_dontDropGun ) && !ReadKey( pkvd, "classify", m_class )
		&& !ReadKey( pkvd, "bloodcolor", m_bloodColor ) && !ReadKey( pkvd, "TriggerCondition", m_triggerCondition )
		&& !ReadKey( pkvd, "provoked_state", m_provoked ) && !ReadStringKey( pkvd, "TriggerTarget", m_iszTriggerTarget )
		&& !ReadStringKey( pkvd, "UseSentence", m_iszUse ) && !ReadStringKey( pkvd, "UnUseSentence", m_iszUnUse )
		&& !ReadStringKey( pkvd, "RefusalSentence", m_iszDecline ))
		BaseClass::KeyValue( pkvd );
}

void CTriggerConfigureMonster::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *pEntity = NULL;
	bool found = false;

	while (( pEntity = UTIL_FindEntityByTargetname( pEntity, STRING( pev->target ), pActivator )) != NULL )
	{
		CBaseMonster *pMonster = pEntity->MyMonsterPointer();
		if ( !pMonster || pEntity->IsPlayer( ))
			continue;
		Configure( pMonster );
		found = true;
	}
	if ( !found )
		ALERT( at_aiconsole, "%s \"%s\": no monster \"%s\"\n", GetClassname(), GetTargetname(), GetTarget( ));
}

static void ChangeFlag( int &flags, int bit, int change )
{
	if ( change > 0 )
		SetBits( flags, bit );
	else if ( change < 0 )
		ClearBits( flags, bit );
}

void CTriggerConfigureMonster::Configure( CBaseMonster *pMonster )
{
	int &spawnflags = pMonster->pev->spawnflags;
	ChangeFlag( spawnflags, SF_MONSTER_GAG, m_gag );
	ChangeFlag( spawnflags, SF_MONSTER_PRISONER, m_prisoner );
	ChangeFlag( spawnflags, SF_MONSTER_PREDISASTER, m_predisaster );
	ChangeFlag( spawnflags, SF_MONSTER_NO_WPN_DROP, m_dontDropGun );
	ChangeFlag( spawnflags, SF_MONSTER_HITMONSTERCLIP, m_monsterClip );
	ChangeFlag( pMonster->pev->flags, FL_MONSTERCLIP, m_monsterClip );

	if ( m_class != 0 )
		pMonster->m_iClass = m_class == -2 ? 0 : m_class;
	if ( m_bloodColor != 0 )
		pMonster->m_bloodColor = m_bloodColor;
	if ( m_triggerCondition != 0 )
		pMonster->m_iTriggerCondition = Q_max( m_triggerCondition, 0 );
	if ( !FStringNull( m_iszTriggerTarget ))
		pMonster->m_iszTriggerTarget = FStrEq( STRING( m_iszTriggerTarget ), "null" ) ? iStringNull : m_iszTriggerTarget;

	CTalkMonster *pTalker = pMonster->MyTalkMonsterPointer();
	if ( !pTalker )
		return;

	if ( m_provoked < 0 )
		pTalker->Forget( bits_MEMORY_PROVOKED | bits_MEMORY_SUSPICIOUS );
	else if ( m_provoked > 0 )
	{
		pTalker->Remember( bits_MEMORY_PROVOKED );
		pTalker->StopFollowing( TRUE );
	}
	if ( !FStringNull( m_iszUse ))
		pTalker->m_iszUse = m_iszUse;
	if ( !FStringNull( m_iszUnUse ))
		pTalker->m_iszUnUse = m_iszUnUse;
	if ( !FStringNull( m_iszDecline ))
		pTalker->m_iszDecline = m_iszDecline;
	pTalker->ApplyCustomSentences();
}
