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
#include "func_tankcontrols.h"
#include "base_tank.h"

LINK_ENTITY_TO_CLASS( func_tankcontrols, CFuncTankControls );
LINK_ENTITY_TO_CLASS( func_tankcontrols_of, CFuncTankControls );	// Opposing Force

BEGIN_DATADESC( CFuncTankControls )
	DEFINE_FIELD( m_hController, FIELD_EHANDLE ),
	DEFINE_FIELD( m_vecControllerUsePos, FIELD_VECTOR ),
	DEFINE_AUTO_ARRAY( m_iTankName, FIELD_STRING ),
	DEFINE_FIELD( m_cTanks, FIELD_INTEGER ),
	DEFINE_FIELD( m_fVerifyTanks, FIELD_BOOLEAN ),
END_DATADESC()

void CFuncTankControls :: Spawn( void )
{
	pev->solid = SOLID_TRIGGER;
	pev->movetype = MOVETYPE_NONE;
	pev->effects |= EF_NODRAW;

	SET_MODEL( edict(), GetModel() );
	UTIL_SetSize( pev, pev->mins, pev->maxs );

	// store pev->target for backward compatibility
	if( m_cTanks < MAX_CONTROLLED_TANKS && !FStringNull( pev->target ))
	{
		m_iTankName[m_cTanks] = pev->target;
		m_cTanks++;
	}

	SetLocalAngles( g_vecZero );
	SetBits( m_iFlags, MF_TRIGGER );
}

void CFuncTankControls :: KeyValue( KeyValueData *pkvd )
{
	// get support for spirit field too
	if( FStrEq( pkvd->szKeyName, "parent" ) || FStrEq( pkvd->szKeyName, "movewith" ))
	{
		m_iParent = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if( m_cTanks < MAX_CONTROLLED_TANKS ) 
	{
		// add this field to the target list
		// this assumes that additional fields are targetnames and their values are delay values.
		char tmp[128];
		UTIL_StripToken( pkvd->szKeyName, tmp );
		m_iTankName[m_cTanks] = ALLOC_STRING( tmp );
		m_cTanks++;
		pkvd->fHandled = TRUE;
	}
}

BOOL CFuncTankControls :: OnControls( CBaseEntity *pTest )
{
	if( m_hParent != NULL && FClassnameIs( m_hParent->pev, "func_tracktrain" ))
	{
		// transform local controller pos through tankcontrols pos
		Vector vecTransformedControlerUsePos = EntityToWorldTransform().VectorTransform( m_vecControllerUsePos );
		if(( vecTransformedControlerUsePos - pTest->GetAbsOrigin() ).Length() < 30 )
		{
			return TRUE;
		}
	}
	else if(( m_vecControllerUsePos - pTest->GetAbsOrigin() ).Length() < 30 )
	{
		return TRUE;
	}

	return FALSE;
}

void CFuncTankControls :: HandleTank ( CBaseEntity *pActivator, CBaseEntity *m_pTank, BOOL activate )
{
	// it's tank entity
	if( m_pTank && m_pTank->IsTank( ))
	{
		if( activate )
		{
			if(((CBaseTank *)m_pTank)->StartControl((CBasePlayer *)pActivator, this ))
			{
				m_iState = STATE_ON; // we have active tank!
			}
		}
		else
		{
			((CBaseTank *)m_pTank)->StopControl( this );
		}
	}
}

void CFuncTankControls :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{ 
	if( !Controller() && useType != USE_OFF )
	{
		if( !pActivator || !( pActivator->IsPlayer( )))
			return;

		if( m_iState != STATE_OFF || ((CBasePlayer *)pActivator)->m_pTank != NULL )
			return;

		// find all specified tanks
		for( int i = 0; i < m_cTanks; i++ )
		{
			CBaseEntity *tryTank = NULL;
	
			// find all tanks with current name
			while( (tryTank = UTIL_FindEntityByTargetname( tryTank, STRING( m_iTankName[i] ))))
			{
				HandleTank( pActivator, tryTank, TRUE );
			}			
		}

		if( m_iState == STATE_ON )
		{
			// we found at least one tank to use, so holster player's weapon
			m_hController = pActivator;
			Controller()->m_pTank = this;

			if( Controller()->m_pActiveItem )
			{
				Controller()->m_pActiveItem->Holster();
				Controller()->pev->weaponmodel = 0;
				// viewmodel reset in tank
			}

			Controller()->m_iHideHUD |= HIDEHUD_WEAPONS;

			// remember where the player's standing, so we can tell when he walks away
			if( m_hParent != NULL && FClassnameIs( m_hParent->pev, "func_tracktrain" ))
			{
				// transform controller pos into local space because parent can be moving
				m_vecControllerUsePos = Controller()->EntityToWorldTransform().VectorITransform( Controller()->GetAbsOrigin() );
			}
			else m_vecControllerUsePos = Controller()->GetAbsOrigin();
		}
	}
	else if( Controller() && useType != USE_ON )
	{
		// find all specified tanks
		for( int i = 0; i < m_cTanks; i++ )
		{
			CBaseEntity *tryTank = NULL;

			// find all tanks with current name
			while(( tryTank = UTIL_FindEntityByTargetname( tryTank, STRING( m_iTankName[i] ))))
			{
				HandleTank( pActivator, tryTank, FALSE );
			}			
		}

		// bring back player's weapons
		if( Controller()->m_pActiveItem )
			Controller()->m_pActiveItem->Deploy();

		Controller()->m_iHideHUD &= ~HIDEHUD_WEAPONS;
		Controller()->m_pTank = NULL;				

		m_hController = NULL;
		m_iState = STATE_OFF;
	}
}

void CFuncTankControls :: TankLost( void )
{
	if( !Controller( ))
		return;

	for( int i = 0; i < m_cTanks; i++ )
	{
		CBaseEntity *pTank = NULL;
		while(( pTank = UTIL_FindEntityByTargetname( pTank, STRING( m_iTankName[i] ))) != NULL )
		{
			if( pTank->IsTank() && ((CBaseTank *)pTank)->Controls() == this )
				return;
		}
	}
	Use( Controller(), this, USE_OFF, 0 );
}

void CFuncTankControls :: UpdateOnRemove( void )
{
	if( Controller( ))
		Use( Controller(), this, USE_OFF, 0 );
	BaseClass::UpdateOnRemove();
}
