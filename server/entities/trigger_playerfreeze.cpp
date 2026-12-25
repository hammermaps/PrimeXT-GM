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
***/

#include "trigger_playerfreeze.h"
#include "player.h"

LINK_ENTITY_TO_CLASS( trigger_playerfreeze, CTriggerPlayerFreeze );

BEGIN_DATADESC( CTriggerPlayerFreeze )
	DEFINE_KEYFIELD( m_iFreezeType, FIELD_INTEGER, "use_type" ),
END_DATADESC()

void CTriggerPlayerFreeze::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "use_type" ))
	{
		m_iFreezeType = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		BaseClass::KeyValue( pkvd );
}

void CTriggerPlayerFreeze::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !pActivator || !pActivator->IsPlayer( ))
		pActivator = UTIL_PlayerByIndex( 1 );
	if( !pActivator )
		return;

	// the key replaces the trigger type
	if( m_iFreezeType != FREEZE_BY_TRIGGER )
		useType = ( m_iFreezeType < 0 ) ? USE_OFF : ( m_iFreezeType > 0 ) ? USE_ON : USE_TOGGLE;

	const bool frozen = FBitSet( pActivator->pev->flags, FL_FROZEN ) != 0;
	if( !ShouldToggle( useType, frozen ))
		return;

	static_cast<CBasePlayer *>( pActivator )->EnableControl( frozen );
	SUB_UseTargets( pActivator, USE_TOGGLE, 0 );
}
