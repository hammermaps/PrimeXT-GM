/*
env_rain.h - rain VFX implementation from Paranoia 1
Copyright (C) 2004 BUzer

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "env_rain.h"

LINK_ENTITY_TO_CLASS( env_rain, CEnvRain );

BEGIN_DATADESC( CEnvRain )
	DEFINE_FIELD( m_bAllowsRain, FIELD_BOOLEAN ),
END_DATADESC()

bool CEnvRain::IsWeather( void )
{
	return !m_bAllowsRain || m_iIntensity > 0;
}

void CEnvRain::KeyValue( KeyValueData *pkvd )
{
	if( !Q_strncmp( pkvd->szKeyName, "m_", 2 ))
		m_bAllowsRain = true;

	if( FStrEq( pkvd->szKeyName, "m_flDistance" ))
	{
		pev->frags = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "m_flWetness" ) || FStrEq( pkvd->szKeyName, "m_flSnow" ) || FStrEq( pkvd->szKeyName, "m_flMist" ))
	{
		// the renderer reads them from the map
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "m_iMode" ))
	{
		pev->impulse = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
	{
		BaseClass::KeyValue( pkvd );
	}
}
