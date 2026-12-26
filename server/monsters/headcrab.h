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
// headcrab.h - tiny, jumpy alien parasite
//=========================================================

#pragma once

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"game.h"

#define CRAB_ATTN_IDLE (float)1.5

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define		HC_AE_JUMPATTACK	( 2 )

class CHeadCrab : public CBaseMonster
{
	DECLARE_CLASS( CHeadCrab, CBaseMonster );
public:
	bool IsDisplaceable( void ) const override { return true; }
	void Spawn( void );
	void Precache( void );
	virtual const char *SoundPrefix( void ) const { return "Headcrab"; }	// of the sound scripts
	void RunTask ( Task_t *pTask );
	void StartTask ( Task_t *pTask );
	void SetYawSpeed ( void );
	virtual void LeapTouch ( CBaseEntity *pOther );
	Vector Center( void );
	Vector BodyTarget( const Vector &posSrc );
	void PainSound( void );
	void DeathSound( void );
	void IdleSound( void );
	void AlertSound( void );
	void PrescheduleThink( void );
	int  Classify ( void );
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	BOOL CheckRangeAttack1 ( float flDot, float flDist );
	BOOL CheckRangeAttack2 ( float flDot, float flDist );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );

	virtual void LeapSound( void );
	virtual void AttackSound( void );
	virtual void BiteSound( void );
	virtual float GetDamageAmount( void ) { return GetSkillValue( "headcrab_dmg_bite" ); }
	virtual int GetVoicePitch( void ) { return 100; }
	virtual float GetSoundVolue( void ) { return 1.0; }
	sound_modifier_t GetVoice( void ) { return { GetSoundVolue(), GetVoicePitch() / 100.0f }; }
	Schedule_t* GetScheduleOfType ( int Type );

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

};

