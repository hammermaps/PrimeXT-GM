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
//=========================================================
// gonome - a zombie whose headcrab has grown for a long time
//=========================================================
#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"

class CGonomeGuts;

class CGonome : public CBaseMonster
{
	DECLARE_CLASS( CGonome, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override;
	bool IsDisplaceable( void ) const override { return true; }
	void SetYawSpeed( void ) override { pev->yaw_speed = 120; }
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	int IgnoreConditions( void ) override;

	void IdleSound( void ) override;
	void AlertSound( void ) override;
	void PainSound( void ) override;
	void DeathSound( void ) override;

	BOOL CheckRangeAttack1( float flDot, float flDist ) override;
	BOOL CheckRangeAttack2( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckMeleeAttack2( float flDot, float flDist ) override { return FALSE; }	// both attacks are ACT_MELEE_ATTACK1
	int SequenceForActivity( Activity activity ) override;
	void SetActivity( Activity NewActivity ) override;
	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;

	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;
	void UpdateOnRemove( void ) override;

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	CGonomeGuts *Guts( const Vector &origin );
	void ClearGuts( void );
	void UnlockPlayer( void );
	void Slash( float side );
	void Bite( bool last );

	float	m_flNextFlinch;
	float	m_flNextThrowTime;
	EHANDLE	m_hGuts;		// in the hand
	EHANDLE	m_hLockedPlayer;	// can't move while it is bitten
	bool	m_fBiting;		// the attack from close
};
