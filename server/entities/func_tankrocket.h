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

#include "base_tank.h"

class CFuncTankRocket : public CBaseTank
{
	DECLARE_CLASS( CFuncTankRocket, CBaseTank );
public:
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	void Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker );

	DECLARE_DATADESC();

private:
	const char *ProjectileName( void ) const { return FStringNull( m_iszProjectile ) ? "rpg_rocket" : STRING( m_iszProjectile ); }

	string_t	m_iszProjectile;
	float	m_flDetonationDelay;
	float	m_flProjectileSpeed;
};