/*
env_beamtrail.cpp - trail behind moving entities
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

#define SF_BEAMTRAIL_OFF		1

class CEnvBeamTrail : public CPointEntity
{
	DECLARE_CLASS( CEnvBeamTrail, CPointEntity );
public:
	void Precache( void );
	void Spawn( void );
	void Think( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	STATE GetState( void ) { return IsActive() ? STATE_ON : STATE_OFF; }

private:
	bool IsActive( void ) const { return !FBitSet( pev->spawnflags, SF_BEAMTRAIL_OFF ); }
	void Send( CBaseEntity *pActivator, bool on );

	int		m_iSprite;	// not saved
};

LINK_ENTITY_TO_CLASS( env_beamtrail, CEnvBeamTrail );

void CEnvBeamTrail::Precache( void )
{
	if( FStringNull( pev->netname ))
		pev->netname = MAKE_STRING( "sprites/smoke.spr" );
	m_iSprite = PRECACHE_MODEL( STRING( pev->netname ));
}

void CEnvBeamTrail::Spawn( void )
{
	Precache();
	if( IsActive( ))
		SetNextThink( 0.1f );
}

void CEnvBeamTrail::Think( void )
{
	Send( this, true );
}

void CEnvBeamTrail::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const bool on = useType == USE_ON || ( useType != USE_OFF && !IsActive( ));

	Send( pActivator, on );
	if( on )
		ClearBits( pev->spawnflags, SF_BEAMTRAIL_OFF );
	else SetBits( pev->spawnflags, SF_BEAMTRAIL_OFF );
}

void CEnvBeamTrail::Send( CBaseEntity *pActivator, bool on )
{
	CBaseEntity *pTarget = this;
	if( !FStringNull( pev->target ))
		pTarget = UTIL_FindEntityByTargetname( NULL, STRING( pev->target ), pActivator );

	while( pTarget )
	{
		MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
			WRITE_BYTE( on ? TE_BEAMFOLLOW : TE_KILLBEAM );
			if( on )
				WRITE_LONG( pTarget->entindex( ));
			else WRITE_SHORT( pTarget->entindex( ));
			if( on )
			{
				WRITE_SHORT( m_iSprite );
				WRITE_BYTE( bound( 1, (int)( pev->health * 10.0f ), 255 ));
				WRITE_BYTE( bound( 1, (int)pev->armorvalue, 255 ));	// width
				WRITE_BYTE( pev->rendercolor.x );
				WRITE_BYTE( pev->rendercolor.y );
				WRITE_BYTE( pev->rendercolor.z );
				WRITE_BYTE( pev->renderamt );
			}
		MESSAGE_END();

		if( FStringNull( pev->target ))
			break;
		pTarget = UTIL_FindEntityByTargetname( pTarget, STRING( pev->target ), pActivator );
	}
}
