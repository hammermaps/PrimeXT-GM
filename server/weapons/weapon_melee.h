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
#include "weapons/melee.h"

class CMeleeWeapon : public CBasePlayerWeapon
{
	DECLARE_CLASS( CMeleeWeapon, CBasePlayerWeapon );
public:
	explicit CMeleeWeapon( const melee_params_t &params );

	void Spawn() override;
	void Precache() override;
	int AddToPlayer( CBasePlayer *pPlayer ) override;

	void EXPORT SwingAgain();
	void EXPORT Smack();
	void DelayDecal( const TraceResult &tr );

	DECLARE_DATADESC();

private:
	const melee_params_t &m_params;
	TraceResult m_trHit;
};
