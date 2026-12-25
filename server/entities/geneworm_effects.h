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
// What the gene worm throws: clouds of acid and the portal that brings a shock trooper.
#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CGeneWormCloud : public CBaseEntity
{
	DECLARE_CLASS( CGeneWormCloud, CBaseEntity );
public:
	static constexpr float SPEED = 1000.0f;

	void Spawn( void ) override;
	void Precache( void ) override;
	void CloudThink( void );
	void CloudTouch( CBaseEntity *pOther );

	static CGeneWormCloud *Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity );

	DECLARE_DATADESC();

private:
	float	m_flFade;		// of renderamt per think
	float	m_flLastFrameTime;
};

class CGeneWormSpawn : public CBaseEntity
{
	DECLARE_CLASS( CGeneWormSpawn, CBaseEntity );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void PortalThink( void );

	static CGeneWormSpawn *Glow( CBaseEntity *worm, const Vector &origin );
	void Launch( const Vector &origin, const Vector &velocity );

	DECLARE_DATADESC();

private:
	enum { STATE_GLOWS, STATE_FLIES, STATE_WARPS, STATE_SHRINKS };

	void CreateBeam( float side );
	void DropTrooper( void );

	int	m_iState;
	int	m_iBeams;
	float	m_flNextStateTime;
	float	m_flLastFrameTime;
	EHANDLE	m_hWorm;
};
