/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/

//=========================================================
// CONTROLLER ZAPBALL
//=========================================================

#include	"controller_energy_ball.h"
#include "entity_sounds.h"
#include "visuals.h"

LINK_ENTITY_TO_CLASS( controller_energy_ball, CControllerZapBall );

static const sound_script_default_t SOUND_ZAP_ELECTRO = { "Controller.ZapElectro", CHAN_STATIC,
	{ "weapons/electro4.wav" }, { 90, 99 }, 0.3f };

static const visual_default_t VISUAL_BALL = visual_default_t( "Controller.ZapBall" ).Model( "sprites/xspark4.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 255 ).Scale( 0.5f );

BEGIN_DATADESC( CControllerZapBall )
	DEFINE_FUNCTION( AnimateThink ),
	DEFINE_FUNCTION( ExplodeTouch ),
END_DATADESC()

void CControllerZapBall :: Spawn( void )
{
	Precache( );
	// motor
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;

	ApplyVisual( this, GetVisual( VISUAL_BALL ));

	UTIL_SetSize( pev, g_vecZero, g_vecZero );

	SetThink( &CControllerZapBall::AnimateThink );
	SetTouch( &CControllerZapBall::ExplodeTouch );

	m_hOwner = Instance( pev->owner );
	pev->dmgtime = gpGlobals->time; // keep track of when ball spawned
	pev->nextthink = gpGlobals->time + 0.1;
}


void CControllerZapBall :: Precache( void )
{
	PrecacheVisual( VISUAL_BALL );
	PRECACHE_MODEL("sprites/xspark4.spr");

	PrecacheSoundScript( SOUND_ZAP_ELECTRO );
}


void CControllerZapBall :: AnimateThink( void  )
{
	SetNextThink( 0.1 );
	
	pev->frame = ((int)pev->frame + 1) % 11;

	if (gpGlobals->time - pev->dmgtime > 5 || GetAbsVelocity().Length() < 10)
	{
		SetTouch( NULL );
		UTIL_Remove( this );
	}
}

void CControllerZapBall::ExplodeTouch( CBaseEntity *pOther )
{
	if (pOther->pev->takedamage)
	{
		TraceResult tr = UTIL_GetGlobalTrace( );

		entvars_t	*pevOwner;
		if (m_hOwner != NULL)
		{
			pevOwner = m_hOwner->pev;
		}
		else
		{
			pevOwner = pev;
		}

		ClearMultiDamage( );
		pOther->TraceAttack(pevOwner, gSkillData.controllerDmgBall, GetAbsVelocity().Normalize(), &tr, DMG_ENERGYBEAM ); 
		ApplyMultiDamage( pevOwner, pevOwner );

		EmitAmbientSoundScript( tr.vecEndPos, "Controller.ZapElectro" );

	}

	UTIL_Remove( this );
}
