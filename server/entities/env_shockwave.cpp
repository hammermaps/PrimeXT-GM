/*
env_shockwave.cpp - growing ring like the attack of a houndeye
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

#define SF_SHOCKWAVE_CENTERED		1
#define SF_SHOCKWAVE_REPEATABLE	2

class CEnvShockwave : public CPointEntity
{
	DECLARE_CLASS( CEnvShockwave, CPointEntity );
public:
	void Precache( void );
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();

private:
	int		m_iTime, m_iRadius, m_iHeight, m_iScrollRate, m_iNoise, m_iFrameRate, m_iStartFrame;
	int		m_iType;
	string_t	m_iszPosition;
	int		m_iSprite;	// not saved
};

LINK_ENTITY_TO_CLASS( env_shockwave, CEnvShockwave );

BEGIN_DATADESC( CEnvShockwave )
	DEFINE_KEYFIELD( m_iTime, FIELD_INTEGER, "m_iTime" ),
	DEFINE_KEYFIELD( m_iRadius, FIELD_INTEGER, "m_iRadius" ),
	DEFINE_KEYFIELD( m_iHeight, FIELD_INTEGER, "m_iHeight" ),
	DEFINE_KEYFIELD( m_iScrollRate, FIELD_INTEGER, "m_iScrollRate" ),
	DEFINE_KEYFIELD( m_iNoise, FIELD_INTEGER, "m_iNoise" ),
	DEFINE_KEYFIELD( m_iFrameRate, FIELD_INTEGER, "m_iFrameRate" ),
	DEFINE_KEYFIELD( m_iStartFrame, FIELD_INTEGER, "m_iStartFrame" ),
	DEFINE_KEYFIELD( m_iType, FIELD_INTEGER, "m_cType" ),
	DEFINE_KEYFIELD( m_iszPosition, FIELD_STRING, "m_iszPosition" ),
END_DATADESC()

void CEnvShockwave::KeyValue( KeyValueData *pkvd )
{
	const struct { const char *name; int &value; } keys[] =
	{
		{ "m_iTime", m_iTime }, { "m_iRadius", m_iRadius }, { "m_iHeight", m_iHeight }, { "m_iScrollRate", m_iScrollRate },
		{ "m_iNoise", m_iNoise }, { "m_iFrameRate", m_iFrameRate }, { "m_iStartFrame", m_iStartFrame }, { "m_cType", m_iType },
	};

	pkvd->fHandled = TRUE;
	for( const auto &key : keys )
	{
		if( FStrEq( pkvd->szKeyName, key.name ))
		{
			key.value = Q_atoi( pkvd->szValue );
			return;
		}
	}

	if( FStrEq( pkvd->szKeyName, "m_iszPosition" ))
	{
		m_iszPosition = ALLOC_STRING( pkvd->szValue );
		return;
	}
	pkvd->fHandled = FALSE;
	BaseClass::KeyValue( pkvd );
}

void CEnvShockwave::Precache( void )
{
	if( FStringNull( pev->netname ))
		pev->netname = MAKE_STRING( "sprites/shockwave.spr" );
	m_iSprite = PRECACHE_MODEL( STRING( pev->netname ));
}

void CEnvShockwave::Spawn( void )
{
	Precache();
}

void CEnvShockwave::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Vector origin;
	if( !TryCalcLocus_Place( this, pActivator, m_iszPosition, origin ))
		return;

	const int width = m_iHeight / 2;	// it is doubled when it is drawn
	if( !FBitSet( pev->spawnflags, SF_SHOCKWAVE_CENTERED ))
		origin.z += width;

	const int type = ( m_iType == TE_BEAMTORUS || m_iType == TE_BEAMDISK ) ? m_iType : TE_BEAMCYLINDER;
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, origin );
		WRITE_BYTE( type );
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z );
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z + m_iRadius );
		WRITE_SHORT( m_iSprite );
		WRITE_BYTE( m_iStartFrame );
		WRITE_BYTE( m_iFrameRate );
		WRITE_BYTE( bound( 1, m_iTime, 255 ));	// in 0.1 s
		WRITE_BYTE( bound( 0, width, 255 ));
		WRITE_BYTE( bound( 0, m_iNoise, 255 ));
		WRITE_BYTE( pev->rendercolor.x );
		WRITE_BYTE( pev->rendercolor.y );
		WRITE_BYTE( pev->rendercolor.z );
		WRITE_BYTE( pev->renderamt );
		WRITE_BYTE( m_iScrollRate );
	MESSAGE_END();

	if( !FBitSet( pev->spawnflags, SF_SHOCKWAVE_REPEATABLE ))
	{
		SetThink( &CBaseEntity::SUB_Remove );
		SetNextThink( 0.0f );
	}
}
