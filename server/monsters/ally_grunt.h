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
// Allied soldiers of Opposing Force: they fight like the human grunt, talk and follow the player like a guard
#pragma once
#include "hgrunt.h"

constexpr int FGRUNT_M249 = 5;	// after the weapons of the human grunt

class CAllyGrunt : public CHGrunt
{
	DECLARE_CLASS( CAllyGrunt, CHGrunt );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	int Classify( void ) override;
	int IRelationship( CBaseEntity *pTarget ) override;
	int ISoundMask( void ) override;
	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int type ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	void PrescheduleThink( void ) override;
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void CheckAmmo( void ) override;
	BOOL CheckRangeAttack1( float flDot, float flDist ) override;
	BOOL CheckRangeAttack2( float flDot, float flDist ) override;
	BOOL NoFriendlyFire( void ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;
	void IdleSound( void ) override;
	void PainSound( void ) override;
	void DeathSound( void ) override;
	void Shoot( void ) override;
	void Shotgun( void ) override;
	CBaseEntity *Kick( void ) override;

	int ObjectCaps( void ) override { return CTalkMonster::ObjectCaps() | FCAP_IMPULSE_USE; }

	// what the enemies leave out
	CTalkMonster *MyTalkMonsterPointer( void ) override { return this; }
	bool IsUsefulFor( CBasePlayer *pPlayer ) override { return CTalkMonster::IsUsefulFor( pPlayer ); }
	void Touch( CBaseEntity *pOther ) override { CTalkMonster::Touch( pOther ); }
	void Killed( entvars_t *pevAttacker, int iGib ) override { CTalkMonster::Killed( pevAttacker, iGib ); }
	void StopFollowing( BOOL clearSchedule ) override { CTalkMonster::StopFollowing( clearSchedule ); }
	int CanPlaySentence( BOOL fDisregardState ) override { return CTalkMonster::CanPlaySentence( fDisregardState ); }
	void PlaySentence( const char *pszSentence, float duration, float volume, float attenuation ) override
	{
		CTalkMonster::PlaySentence( pszSentence, duration, volume, attenuation );
	}
	void PlayScriptedSentence( const char *pszSentence, float duration, float volume, float attenuation, BOOL bConcurrent, CBaseEntity *pListener ) override
	{
		CTalkMonster::PlayScriptedSentence( pszSentence, duration, volume, attenuation, bConcurrent, pListener );
	}

	const char *FriendName( int arrayNumber ) override;
	int MaxFollowers( void ) override { return 6; }
	void DeclineFollowing( void ) override;
	void PlayCallForMedic( void ) override;
	int SequenceForActivity( Activity activity ) override;

	int	m_iHead = -1;	// key "head", -1 depends on the weapon, less than -1 is a random one

	CUSTOM_SCHEDULES;
	DECLARE_DATADESC();

protected:
	const char *DefaultModel( void ) override { return "models/hgrunt_opfor.mdl"; }
	float DefaultHealth( void ) override;
	float GrenadeSpeed( void ) override;
	float KickDamage( void ) override;
	void AddDefaultWeapons( void ) override {}	// unarmed, the specialists have their pistol
	void Equip( void ) override;
	void PrecacheSounds( void ) override;
	virtual void PrecacheGuns( void );
	const char *SoundName( Sound sound ) override;
	const char *SentenceGroup( int sentence ) override;
	int &Question( void ) override;
	const char *ShootSequence( void ) override;
	const char *GunToDrop( void ) override;
	bool HasGun( void ) override;
	void HideGun( void ) override;
	void GrenadeThrown( bool launched ) override;

	virtual const char *VoiceSound( int sound );	// VOICE_*
	virtual int VoicePitch( void );
	virtual bool CanShoot( void );			// has a weapon that shoots
	virtual bool CanShootOnRope( void );
	virtual Schedule_t *PeacefulSchedule( void ) { return NULL; }	// before it looks after the player

	enum { VOICE_PAIN, VOICE_DIE, VOICE_MEDIC };

	void TalkInit( void );
	bool FriendNear( const Vector &position, float radius );
	const char *SpeechGroup( const char *name );	// with the prefix of the map

	int	m_iBulletShell, m_iBulletLink;		// of the M249, don't save, precache
	bool	m_bLinkNext;
};

// comes down on a rope
class CAllyGruntRepel : public CHGruntRepel
{
	DECLARE_CLASS( CAllyGruntRepel, CHGruntRepel );
public:
	char *TrooperName( void ) override { return "monster_human_grunt_ally"; }
	void ConfigureTrooper( CBaseMonster *pTrooper ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	int		m_iHead = -1;
	int		m_iFollowPolicy;
	string_t	m_iszUse, m_iszUnUse, m_iszDecline, m_iszSpeakAs;
};
