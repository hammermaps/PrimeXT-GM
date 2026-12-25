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
// Projectile of the voltigore of Opposing Force: a slow ball of lightning that hurts everything near its way

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CChargedBolt : public CBaseEntity
{
	DECLARE_CLASS( CChargedBolt, CBaseEntity );
public:
	static constexpr float SPEED = 1000.0f;

	void Precache( void ) override;
	void Spawn( void ) override;
	void UpdateOnRemove( void ) override;

	void AnimateThink( void );
	void FlyThink( void );
	void FadeThink( void );
	void BoltTouch( CBaseEntity *pOther );

	static CChargedBolt *Hold( CBaseEntity *owner, const Vector &origin );	// harmless until Throw
	void Throw( const Vector &velocity );
	static CChargedBolt *Shoot( CBaseEntity *owner, const Vector &origin, const Vector &angles, const Vector &velocity );

	DECLARE_DATADESC();

private:
	static constexpr int BEAM_COUNT = 8;

	void Animate( float interval );
	void ArmBeam( float side );
	void ClearBeams( void );
	void HurtNearby( void );
	float Damage( void );

	EHANDLE	m_hBeams[BEAM_COUNT];	// not saved
	int	m_iNextBeam;
	float	m_flNextHurtTime;
	float	m_flEndTime;
};
