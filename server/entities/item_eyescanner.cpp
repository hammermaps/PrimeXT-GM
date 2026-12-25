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
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "entity_sounds.h"
#include "key_reader.h"
#include "skill_values.h"

#define SF_EYESCANNER_SOLID	BIT( 2 )

//-------------------------------------------------------------
// Retinal scanner: decides after some seconds by who used it
//-------------------------------------------------------------

static const sound_script_default_t SOUND_GRANTED = { "EyeScanner.Granted", CHAN_ITEM, { "buttons/blip2.wav" } };
static const sound_script_default_t SOUND_DENIED = { "EyeScanner.Denied", CHAN_ITEM, { "buttons/button11.wav" } };
static const sound_script_default_t SOUND_BEEP = { "EyeScanner.Beep", CHAN_BODY, { "buttons/blip1.wav" } };
static const sound_script_default_t SOUND_GRANTED_SENTENCE = { "EyeScanner.GrantedSentence", CHAN_VOICE, {} };
static const sound_script_default_t SOUND_DENIED_SENTENCE = { "EyeScanner.DeniedSentence", CHAN_VOICE, {} };

class CItemEyeScanner : public CBaseAnimating
{
	DECLARE_CLASS( CItemEyeScanner, CBaseAnimating );
public:
	void KeyValue( KeyValueData *pkvd );
	void Spawn( void );
	void Precache( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int ObjectCaps( void ) { return BaseClass::ObjectCaps() | FCAP_IMPULSE_USE | FCAP_ONLYVISIBLE_USE; }
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) { return 0; }
	STATE GetState( void ) { return m_state == CLOSED ? STATE_OFF : STATE_ON; }
	bool IsUsefulFor( CBasePlayer *pPlayer ) override { return m_state == CLOSED && MayUnlock( pPlayer ); }

	DECLARE_DATADESC();

private:
	enum { CLOSED, OPENING, OPEN, CLOSING };

	void ScanThink( void );
	void SetState( int state );
	bool MayUnlock( CBaseEntity *user );
	void Play( const sound_script_default_t &sound, string_t custom );

	int	m_state;
	int	m_beeps;
	float	m_resultTime;	// 0: no scan
	float	m_sentenceTime;	// 0: nothing to say
	float	m_sentenceDelay;
	bool	m_willUnlock;
	bool	m_wasUnlocked;
	string_t	m_unlockedTarget;
	string_t	m_lockedTarget;
	string_t	m_unlockerName;	// targetname or class
	string_t	m_grantedSentence;
	string_t	m_deniedSentence;
};

LINK_ENTITY_TO_CLASS( item_eyescanner, CItemEyeScanner );

BEGIN_DATADESC( CItemEyeScanner )
	DEFINE_FIELD( m_state, FIELD_INTEGER ),
	DEFINE_FIELD( m_beeps, FIELD_INTEGER ),
	DEFINE_FIELD( m_resultTime, FIELD_TIME ),
	DEFINE_FIELD( m_sentenceTime, FIELD_TIME ),
	DEFINE_KEYFIELD( m_sentenceDelay, FIELD_FLOAT, "sentence_delay" ),
	DEFINE_FIELD( m_willUnlock, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_wasUnlocked, FIELD_BOOLEAN ),
	DEFINE_KEYFIELD( m_unlockedTarget, FIELD_STRING, "unlocked_target" ),
	DEFINE_KEYFIELD( m_lockedTarget, FIELD_STRING, "locked_target" ),
	DEFINE_KEYFIELD( m_unlockerName, FIELD_STRING, "unlockersname" ),
	DEFINE_KEYFIELD( m_grantedSentence, FIELD_STRING, "granted_sentence" ),
	DEFINE_KEYFIELD( m_deniedSentence, FIELD_STRING, "denied_sentence" ),
	DEFINE_FUNCTION( ScanThink ),
END_DATADESC()

void CItemEyeScanner::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "reset_delay" ))	// written by the editor of Decay, without effect
		pkvd->fHandled = TRUE;
	else if( !ReadStringKey( pkvd, "unlocked_target", m_unlockedTarget )
		&& !ReadStringKey( pkvd, "locked_target", m_lockedTarget )
		&& !ReadStringKey( pkvd, "unlockersname", m_unlockerName )
		&& !ReadStringKey( pkvd, "granted_sentence", m_grantedSentence )
		&& !ReadStringKey( pkvd, "denied_sentence", m_deniedSentence )
		&& !ReadKey( pkvd, "sentence_delay", m_sentenceDelay ))
		BaseClass::KeyValue( pkvd );
}

void CItemEyeScanner::Precache( void )
{
	PRECACHE_MODEL( FStringNull( pev->model ) ? "models/eye_scanner.mdl" : GetModel( ));
	for( const sound_script_default_t *sound : { &SOUND_GRANTED, &SOUND_DENIED, &SOUND_BEEP, &SOUND_GRANTED_SENTENCE, &SOUND_DENIED_SENTENCE } )
		PrecacheSoundScript( *sound );
	for( string_t sound : { pev->noise, pev->noise1, pev->noise2 } )
	{
		if( !FStringNull( sound ))
			PRECACHE_SOUND( (char *)STRING( sound ));
	}
}

void CItemEyeScanner::Spawn( void )
{
	Precache();
	const bool solid = FBitSet( pev->spawnflags, SF_EYESCANNER_SOLID );
	pev->solid = solid ? SOLID_SLIDEBOX : SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->takedamage = DAMAGE_NO;
	SET_MODEL( edict(), FStringNull( pev->model ) ? "models/eye_scanner.mdl" : GetModel( ));
	SetState( CLOSED );
	if( !SetSequenceSafeBox( solid ? 1.0f : 10.0f ))
		UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 72 ));
	RelinkEntity( TRUE );
}

void CItemEyeScanner::SetState( int state )
{
	static const struct { Activity activity; const char *name; } sequences[] =
	{
		{ ACT_CROUCHIDLE, "idle_closed" }, { ACT_STAND, "activate" }, { ACT_IDLE, "idle_open" }, { ACT_CROUCH, "deactivate" },
	};
	m_state = state;
	int sequence = LookupActivity( sequences[state].activity );
	if( sequence < 0 )
		sequence = LookupSequence( sequences[state].name );
	pev->sequence = Q_max( sequence, 0 );
	pev->frame = 0;
	ResetSequenceInfo();
}

void CItemEyeScanner::Play( const sound_script_default_t &sound, string_t custom )
{
	sound_modifier_t modifier;
	if( !FStringNull( custom ))
		modifier.wave = STRING( custom );
	EmitSoundScript( sound.name, modifier );
}

bool CItemEyeScanner::MayUnlock( CBaseEntity *user )
{
	if( !user )
		return false;
	if( FStringNull( m_unlockerName ))
		return !user->IsPlayer();
	return FStrEq( user->GetTargetname(), STRING( m_unlockerName )) || FClassnameIs( user->pev, STRING( m_unlockerName ));
}

void CItemEyeScanner::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( pCaller && pCaller->IsPlayer() && m_state != CLOSED )
		return;

	const float SCAN_TIME = 3.0f;
	if( !m_willUnlock && MayUnlock( pActivator ? pActivator : pCaller ))
	{
		m_willUnlock = true;
		m_resultTime = gpGlobals->time + SCAN_TIME;
	}
	if( m_state == CLOSED || m_state == CLOSING )
	{
		m_resultTime = gpGlobals->time + SCAN_TIME;
		SetState( OPENING );
	}
	SetThink( &CItemEyeScanner::ScanThink );
	SetNextThink( 0.1 );
}

void CItemEyeScanner::ScanThink( void )
{
	StudioFrameAdvance();
	if( m_fSequenceFinished && ( m_state == OPENING || m_state == CLOSING ))
		SetState( m_state == OPENING ? OPEN : CLOSED );

	if( m_state == OPEN )
	{
		pev->skin = m_beeps++ % 3 + 1;
		Play( SOUND_BEEP, pev->noise2 );
	}

	if( m_resultTime != 0.0f && m_resultTime <= gpGlobals->time )
	{
		m_wasUnlocked = m_willUnlock;
		m_willUnlock = false;
		m_resultTime = 0.0f;
		m_beeps = 0;
		pev->skin = 0;
		SetState( CLOSING );

		Play( m_wasUnlocked ? SOUND_GRANTED : SOUND_DENIED, m_wasUnlocked ? pev->noise : pev->noise1 );
		m_sentenceTime = gpGlobals->time + ( m_sentenceDelay > 0.0f ? m_sentenceDelay : SkillValue( "eyescanner_sentence_delay" ));
		const string_t target = m_wasUnlocked ? m_unlockedTarget : m_lockedTarget;
		if( !FStringNull( target ))
			SUB_UseTargets( this, USE_TOGGLE, 0, target );
	}
	if( m_sentenceTime != 0.0f && m_sentenceTime <= gpGlobals->time )
	{
		m_sentenceTime = 0.0f;
		Play( m_wasUnlocked ? SOUND_GRANTED_SENTENCE : SOUND_DENIED_SENTENCE, m_wasUnlocked ? m_grantedSentence : m_deniedSentence );
	}

	if( m_state != CLOSED || m_sentenceTime != 0.0f )
		SetNextThink( 0.11 );
}
