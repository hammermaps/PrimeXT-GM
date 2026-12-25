/*
trigger_safe_fall.cpp - the next landing of a player does no damage
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "triggers.h"
#include "player.h"

class CTriggerSafeFall : public CBaseTrigger
{
	DECLARE_CLASS( CTriggerSafeFall, CBaseTrigger );
public:
	void Spawn( void ) override;
	void FallTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();
};

LINK_ENTITY_TO_CLASS( trigger_safe_fall, CTriggerSafeFall );

BEGIN_DATADESC( CTriggerSafeFall )
	DEFINE_FUNCTION( FallTouch ),
END_DATADESC()

void CTriggerSafeFall::Spawn( void )
{
	InitTrigger();
	SetTouch( &CTriggerSafeFall::FallTouch );
}

void CTriggerSafeFall::FallTouch( CBaseEntity *pOther )
{
	if( pOther->IsPlayer() && !FBitSet( pOther->pev->flags, FL_ONGROUND ) && !IsLockedByMaster( pOther ))
		((CBasePlayer *)pOther)->m_fSafeFall = TRUE;
}
