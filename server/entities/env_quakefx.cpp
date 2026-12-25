/*
env_quakefx.cpp - particle effects of Quake
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

#define SF_QUAKEFX_REPEATABLE		1

class CEnvQuakeFx : public CPointEntity
{
	DECLARE_CLASS( CEnvQuakeFx, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
};

LINK_ENTITY_TO_CLASS( env_quakefx, CEnvQuakeFx );

void CEnvQuakeFx::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Vector origin;
	if( !TryCalcLocus_Place( this, pActivator, pev->message, origin ))
		return;

	const int type = pev->impulse;
	switch( type )
	{
	case TE_TAREXPLOSION:
	case TE_LAVASPLASH:
	case TE_TELEPORT:
	case TE_EXPLOSION2:
	case TE_IMPLOSION:
	case TE_PARTICLEBURST:
		break;
	default:	// any other message has other values, the client would lose track
		ALERT( at_error, "%s %s: unknown effect %d\n", GetClassname(), GetTargetname(), type );
		return;
	}

	const int duration = bound( 0, (int)( pev->health * 10.0f ), 255 );
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( type );
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z );
		if( type == TE_PARTICLEBURST )
		{
			WRITE_SHORT( pev->armortype );	// radius
			WRITE_BYTE( pev->frags );		// color
			WRITE_BYTE( duration );
		}
		else if( type == TE_EXPLOSION2 )
		{
			WRITE_BYTE( 0 );	// first color
			WRITE_BYTE( 1 );	// number of colors
		}
		else if( type == TE_IMPLOSION )
		{
			WRITE_BYTE( bound( 0, (int)pev->armortype, 255 ));	// radius
			WRITE_BYTE( bound( 0, (int)pev->armorvalue, 255 ));	// count
			WRITE_BYTE( duration );
		}
	MESSAGE_END();

	if( !FBitSet( pev->spawnflags, SF_QUAKEFX_REPEATABLE ))
	{
		SetThink( &CBaseEntity::SUB_Remove );
		SetNextThink( 0.0f );
	}
}
