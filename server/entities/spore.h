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
// Spore grenade of Opposing Force: bounces and explodes after some time, or flies straight as a rocket.

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "ggrenade.h"

class CSpore : public CGrenade
{
	DECLARE_CLASS( CSpore, CGrenade );
public:
	enum Type { THROWN = 0, ROCKET, LAUNCHED, PUKED };

	void Precache( void );
	void Spawn( void );
	void UpdateOnRemove( void );

	void FlyThink( void );
	void ExplodeSpore( void );
	void RocketTouch( CBaseEntity *pOther );
	void SporeTouch( CBaseEntity *pOther );

	// time 0: the usual time of the type
	static CSpore *Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity, Type type, float time = 0.0f );

	DECLARE_DATADESC();

private:
	int	m_type;
	float	m_explodeTime;
	float	m_soundTime;
	EHANDLE	m_hSprite;
};
