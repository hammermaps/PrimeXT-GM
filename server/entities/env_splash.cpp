/*
env_splash.cpp - spray of small particles in one color
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "user_messages.h"

class CEnvSplash : public CPointEntity
{
	DECLARE_CLASS( CEnvSplash, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();

private:
	int		m_iCount;
};

LINK_ENTITY_TO_CLASS( env_splash, CEnvSplash );

BEGIN_DATADESC( CEnvSplash )
	DEFINE_KEYFIELD( m_iCount, FIELD_INTEGER, "count" ),
END_DATADESC()

void CEnvSplash::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "count" ))
	{
		m_iCount = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else BaseClass::KeyValue( pkvd );
}

void CEnvSplash::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( m_iCount <= 0 )
		return;

	const Vector origin = GetAbsOrigin();
	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector dir = gpGlobals->v_forward;

	MESSAGE_BEGIN( MSG_PVS, gmsgSplash, origin );
		WRITE_SHORT( Q_min( m_iCount, 1024 ));
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z );
		WRITE_COORD( dir.x );
		WRITE_COORD( dir.y );
		WRITE_COORD( dir.z );
		WRITE_BYTE( pev->rendercolor.x );
		WRITE_BYTE( pev->rendercolor.y );
		WRITE_BYTE( pev->rendercolor.z );
	MESSAGE_END();
}
