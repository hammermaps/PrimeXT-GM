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
// Alien slave monster
//=========================================================

#pragma once

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"squadmonster.h"
#include	"schedule.h"
#include	"env_beam.h"
#include	"weapons.h"
#include	"soundent.h"

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define		ISLAVE_AE_CLAW		( 1 )
#define		ISLAVE_AE_CLAWRAKE	( 2 )
#define		ISLAVE_AE_ZAP_POWERUP	( 3 )
#define		ISLAVE_AE_ZAP_SHOOT		( 4 )
#define		ISLAVE_AE_ZAP_DONE		( 5 )

#define		ISLAVE_MAX_BEAMS	8

class CISlave : public CSquadMonster
{
	DECLARE_CLASS( CISlave, CSquadMonster );
public:
	bool IsDisplaceable( void ) const override { return true; }
	void Spawn( void );
	void Precache( void );
	void SetYawSpeed( void );
	int  ISoundMask( void );
	int  Classify ( void );
	int  IRelationship( CBaseEntity *pTarget );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	BOOL CheckRangeAttack1 ( float flDot, float flDist );
	BOOL CheckRangeAttack2 ( float flDot, float flDist );
	void CallForHelp( char *szClassname, float flDist, EHANDLE hEnemy, Vector &vecLocation );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType);
	int TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType);

	void DeathSound( void );
	void PainSound( void );
	void AlertSound( void );
	void IdleSound( void );

	void Killed( entvars_t *pevAttacker, int iGib );

	void StartTask ( Task_t *pTask );
	Schedule_t *GetSchedule( void );
	Schedule_t *GetScheduleOfType ( int Type );

	CUSTOM_SCHEDULES;
	DECLARE_DATADESC();

	CBeam *CreateBeam( const struct visual_default_t &standard, const struct visual_default_t &colour );
	void ClearBeams( );
	void ArmBeam( int side );
	void WackBeam( int side, CBaseEntity *pEntity );
	void ZapBeam( int side );
	void BeamGlow( void );
	void KeyValue( KeyValueData *pkvd );

	// energy from zapping pays for healing and reviving others of its kind, as in featureful
	float MaxEnergy( void ) const { return pev->max_health; }
	void SpendEnergy( float energy );
	float NativeResource( void ) override { return Q_max( m_flEnergy, 0.0f ); }
	void SpendNativeResource( float amount ) override { m_flEnergy -= amount; }
	bool CanBeRevived( CBaseEntity *pEntity ) const;
	bool IsWounded( CBaseEntity *pEntity ) const;
	Schedule_t *GetHealSchedule( void );
	void Revive( CISlave *pDead );

	int	m_iBravery;
	CBeam	*m_pBeam[ISLAVE_MAX_BEAMS];
	int	m_iBeams;
	float	m_flNextAttack;
	int	m_voicePitch;
	sound_modifier_t GetVoice( void ) const { return { 1.0f, m_voicePitch / 100.0f }; }

	EHANDLE	m_hDead;	// the friend to heal or revive
	float	m_flEnergy;
	float	m_flNextHealCheck;
	bool	m_fWasRevived;	// only once
	float	m_flFullHealth;	// dying overwrites max_health

};
