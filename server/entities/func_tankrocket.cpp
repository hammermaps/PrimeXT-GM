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
#include "func_tankrocket.h"
#include "key_reader.h"
#include "projectiles.h"

LINK_ENTITY_TO_CLASS( func_tankrocket, CFuncTankRocket );
LINK_ENTITY_TO_CLASS( func_tankrocket_of, CFuncTankRocket );	// Opposing Force

BEGIN_DATADESC( CFuncTankRocket )
	DEFINE_KEYFIELD( m_iszProjectile, FIELD_STRING, "projectile_name" ),
	DEFINE_KEYFIELD( m_flDetonationDelay, FIELD_FLOAT, "detonation_delay" ),
	DEFINE_KEYFIELD( m_flProjectileSpeed, FIELD_FLOAT, "projectile_speed" ),
END_DATADESC()

void CFuncTankRocket :: KeyValue( KeyValueData *pkvd )
{
	if( ReadStringKey( pkvd, "projectile_name", m_iszProjectile ) || ReadKey( pkvd, "detonation_delay", m_flDetonationDelay )
		|| ReadKey( pkvd, "projectile_speed", m_flProjectileSpeed ))
		return;
	BaseClass::KeyValue( pkvd );
}

void CFuncTankRocket :: Precache( void )
{
	PrecacheProjectile( this, ProjectileName( ));
	BaseClass::Precache();

	m_bulletType = TANK_BULLET_OTHER;
}

void CFuncTankRocket :: Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker )
{
	if( m_fireLast != 0 )
	{
		int bulletCount = (gpGlobals->time - m_fireLast) * m_fireRate;

		if( bulletCount > 0 )
		{
			// the player who fires gets the kills
			CBaseEntity *pAttacker = CBaseEntity::Instance( pevAttacker );
			projectile_launch_t launch;
			launch.name = ProjectileName();
			launch.origin = barrelEnd;
			launch.angles = GetAbsAngles();
			launch.direction = forward;
			launch.owner = pAttacker ? pAttacker : this;
			launch.speed = m_flProjectileSpeed;
			launch.time = m_flDetonationDelay;

			for( int i = 0; i < bulletCount && TakeBullet(); i++ )
				LaunchProjectile( launch );
			BaseClass::Fire( barrelEnd, forward, pev );
		}
	}
	else
	{
		BaseClass::Fire( barrelEnd, forward, pev );
	}
}