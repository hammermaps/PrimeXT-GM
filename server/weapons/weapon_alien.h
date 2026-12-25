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

#pragma once

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"

class CGrappleTip;
class CGrappleWeaponContext;

class CGrapple : public CBasePlayerWeapon
{
	DECLARE_CLASS( CGrapple, CBasePlayerWeapon );
public:
	CGrapple();
	void Spawn() override;
	void Precache() override;
	int AddToPlayer( CBasePlayer *pPlayer ) override;
	void UpdateOnRemove() override;

	void Attack();		// each frame while the button is held
	void Release();
	void Ready() { m_missed = false; }
	bool IsActive() const { return m_active; }

	DECLARE_DATADESC();

private:
	void Shoot();
	void Pull();
	void Bite();
	void RemoveTongue();

	EHANDLE	m_hTip, m_hBeam;
	BOOL	m_active;
	bool	m_missed;		// wait until the button is released
	bool	m_wasStuck;
	float	m_shootTime;	// 0: the tongue is out
	float	m_biteTime;
};

// false if there is no target
bool Displacer_Teleport( CBasePlayer *player );
CBaseEntity *Displacer_EarthTarget( const Vector &nearest );
