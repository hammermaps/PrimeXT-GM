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
// Round of a grenade launcher: bounces off walls, explodes at once on a living target

#pragma once
#include "ggrenade.h"

class CGrenadeRound : public CGrenade
{
	DECLARE_CLASS( CGrenadeRound, CGrenade );
public:
	void Spawn( void );
	void Precache( void );
	void GrenadeTouch( CBaseEntity *pOther );
	void GrenadeThink( void );
	static CGrenadeRound *Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &direction, float speed, float time );

	DECLARE_DATADESC();

private:
	int m_iTrail;
};
