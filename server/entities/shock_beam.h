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
// Projectile of the shock rifle and the shock trooper of Opposing Force

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CShockBeam : public CBaseAnimating
{
	DECLARE_CLASS( CShockBeam, CBaseAnimating );
public:
	static constexpr float SPEED = 2000.0f;

	void Precache( void );
	void Spawn( void );
	void Touch( CBaseEntity *pOther );
	void UpdateOnRemove( void );
	void FlyThink( void );

	static CShockBeam *Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity );

	DECLARE_DATADESC();

private:
	float Damage( void );
	void ClearEffects( void );

	EHANDLE	m_hEffects[3];	// two beams and a sprite
};
