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
// shock roach - the living weapon of the shock troopers
//=========================================================
#pragma once
#include "headcrab.h"

class CShockRoach : public CHeadCrab
{
	DECLARE_CLASS( CShockRoach, CHeadCrab );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void MonsterThink( void ) override;
	void LeapTouch( CBaseEntity *pOther ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	int ObjectCaps( void ) override;
	bool IsUsefulFor( CBasePlayer *pPlayer ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;
	BOOL ShouldFadeOnDeath( void ) override;

	void IdleSound( void ) override;
	void AlertSound( void ) override;
	void PainSound( void ) override;
	void DeathSound( void ) override;
	void LeapSound( void ) override;
	void AttackSound( void ) override;
	void BiteSound( void ) override;
	float GetDamageAmount( void ) override;

	DECLARE_DATADESC();

private:
	bool GiveAsWeapon( CBaseEntity *pOther );

	float	m_flBirthTime;
	float	m_flDieTime;	// 0: never
	bool	m_fFromTrooper;
};
