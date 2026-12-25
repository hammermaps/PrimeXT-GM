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
#include "func_tanklaser.h"

LINK_ENTITY_TO_CLASS( func_tanklaser, CFuncTankLaser );
LINK_ENTITY_TO_CLASS( func_tanklaser_of, CFuncTankLaser );	// Opposing Force

BEGIN_DATADESC( CFuncTankLaser )
	DEFINE_FIELD( m_hLaser, FIELD_EHANDLE ),
	DEFINE_FIELD( m_laserTime, FIELD_TIME ),
END_DATADESC()

void CFuncTankLaser :: Activate( void )
{
	CLaser *pLaser = GetLaser();

	if( !pLaser )
	{
		ALERT( at_error, "Laser tank with no env_laser!\n" );
		UTIL_Remove( this );
		return;
	}
	else
	{
		ClearBits( pev->flags, FL_ALWAYSTHINK );
		pLaser->TurnOff();
	}

	m_bulletType = TANK_BULLET_OTHER;

	BaseClass::Activate();
}

void CFuncTankLaser :: KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "laserentity" ))
	{
		pev->message = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
	{
		BaseClass::KeyValue( pkvd );
	}
}

CLaser *CFuncTankLaser :: GetLaser( void )
{
	if( m_hLaser != NULL )
		return (CLaser *)(CBaseEntity *)m_hLaser;

	CBaseEntity *pEntity;

	pEntity = UTIL_FindEntityByTargetname( NULL, STRING( pev->message ));

	while( pEntity )
	{
		// Found the laser
		if( FClassnameIs( pEntity->pev, "env_laser" ))
		{
			m_hLaser = pEntity;
			return (CLaser *)pEntity;
		}
		else
		{
			pEntity = UTIL_FindEntityByTargetname( pEntity, STRING( pev->message ));
		}
	}
	return NULL;
}

void CFuncTankLaser :: StopFire( void )
{
	ClearBits( pev->flags, FL_ALWAYSTHINK );
	if( m_hLaser != NULL )
		GetLaser()->TurnOff();
}

void CFuncTankLaser :: SpecialThink( void )
{
	if( m_hLaser != NULL && gpGlobals->time > m_laserTime && GetLaser()->GetState() == STATE_ON )
	{
		ClearBits( pev->flags, FL_ALWAYSTHINK );
		GetLaser()->TurnOff();
	}
}

void CFuncTankLaser :: Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker )
{
	TraceResult tr;

	CLaser *pLaser = GetLaser();

	if( m_fireLast != 0 && pLaser )
	{
		// TankTrace needs gpGlobals->v_up, etc.
		UTIL_MakeAimVectors( GetAbsAngles( ));

		int bulletCount = (gpGlobals->time - m_fireLast) * m_fireRate;
		if( bulletCount )
		{
			for( int i = 0; i < bulletCount && TakeBullet(); i++ )
			{
				pLaser->SetAbsOrigin( barrelEnd );
				TankTrace( barrelEnd, forward, gTankSpread[m_spread], tr );
				
				m_laserTime = gpGlobals->time + 0.05f;	// long enough to be seen
				pLaser->TurnOn();
				// a blocked tank does not think, the laser would stay on
				if( pev->solid != SOLID_NOT )
					SetBits( pev->flags, FL_ALWAYSTHINK );
				pLaser->pev->dmgtime = gpGlobals->time - 1.0f;
				pLaser->FireAtPoint( barrelEnd, tr );
				pLaser->DontThink();
			}

			BaseClass::Fire( barrelEnd, forward, pev );
		}
	}
	else
	{
		BaseClass::Fire( barrelEnd, forward, pev );
	}
}
