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
// Mortar of Opposing Force: aims itself or gets turned with func_op4mortarcontroller

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "ggrenade.h"

class CMortarShell : public CGrenade
{
	DECLARE_CLASS( CMortarShell, CGrenade );
public:
	void Precache( void );
	void Spawn( void );
	void FlyThink( void );
	void ShellTouch( CBaseEntity *pOther );

	static CMortarShell *Shoot( CBaseEntity *owner, const Vector &origin, const Vector &velocity );

	DECLARE_DATADESC();

private:
	void PointForward( void );

	float	m_trailEnd;
	float	m_dangerSoundTime;
	bool	m_whistled;
};

class COp4Mortar : public CBaseMonster
{
	DECLARE_CLASS( COp4Mortar, CBaseMonster );
public:
	void Precache( void );
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int TakeDamage( entvars_t *, entvars_t *, float, int ) { return 0; }
	int ObjectCaps( void ) { return 0; }
	int IRelationship( CBaseEntity *pTarget );
	STATE GetState( void );

	void MortarThink( void );
	void Turn( int axis, int direction );	// by a controller

	enum { AXIS_VERTICAL = 0, AXIS_HORIZONTAL };

	DECLARE_DATADESC();

private:
	void Rotate( float pitch, float yaw );
	void TurnToTarget( void );
	void Fire( CBaseEntity *owner, float speed );
	CBaseEntity *FindTarget( void );

	int	m_velocity;
	int	m_minYaw, m_maxYaw;
	float	m_minRange, m_maxRange;
	float	m_fireDelay;

	Vector	m_gunAngles;	// x: up, y: to the side
	Vector	m_idealVelocity;	// of the shell to hit the enemy, 0 if there is no way
	float	m_turnTime, m_fireTime, m_aimTime, m_searchTime, m_soundTime;
};
