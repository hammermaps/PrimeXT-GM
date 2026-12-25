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
// Ball of the displacer of Opposing Force: removes monsters it hits and explodes

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CDisplacerBall : public CBaseEntity
{
	DECLARE_CLASS( CDisplacerBall, CBaseEntity );
public:
	static constexpr float SPEED = 500.0f;

	void Precache( void );
	void Spawn( void );
	void UpdateOnRemove( void );

	void FlyThink( void );
	void BallTouch( CBaseEntity *pOther );
	void DisplaceThink( void );
	void ExplodeThink( void );

	static CDisplacerBall *Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity );
	// the player teleports itself: only the effect and the explosion
	static void CreateAt( CBaseEntity *owner, const Vector &origin );

	DECLARE_DATADESC();

private:
	void ArmBeam( float side );
	void ClearBeams( void );
	void Collapse( void );	// ring and light, the explosion follows

	static constexpr int MAX_BEAMS = 8;
	EHANDLE	m_hBeams[MAX_BEAMS];
	int	m_nextBeam;
	EHANDLE	m_hTarget;
	float	m_animTime;
};
