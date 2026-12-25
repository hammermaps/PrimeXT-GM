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
// pit drone - predator of Race X that shoots its spikes
//=========================================================
#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"

class CPitdrone : public CBaseMonster
{
	DECLARE_CLASS( CPitdrone, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	int Classify( void ) override;
	int ISoundMask( void ) override;
	bool IsDisplaceable( void ) const override { return true; }
	const char *OwnGibs( int &count ) override;
	void SetYawSpeed( void ) override { pev->yaw_speed = 90; }
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	int IgnoreConditions( void ) override;

	void IdleSound( void ) override;
	void AlertSound( void ) override;
	void PainSound( void ) override;
	void DeathSound( void ) override;

	BOOL CheckMeleeAttack1( float flDot, float flDist ) override;
	BOOL CheckRangeAttack1( float flDot, float flDist ) override;
	void CheckAmmo( void ) override;
	void RunAI( void ) override;
	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	void ShowSpikes( void );
	void ShootSpike( void );

	int	m_iInitialAmmo;		// 0: all spikes, less: never has any
	float	m_flLastHurtTime;
	float	m_flNextSpitTime;
	float	m_flNextHopTime;
	bool	m_fLeftClaw;		// used for the next slash
};
