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
#include "item_airtank.h"
#include "entity_sounds.h"

// silent unless sound/soundscripts.json gives them files
static const sound_script_default_t SOUND_HOOK_AIRTANK_REFILL = { "AirTank.Refill", CHAN_ITEM, {} };

LINK_ENTITY_TO_CLASS(item_airtank, CAirtank);

static const sound_script_default_t SOUND_SUPPLY = { "AirTank.Supply", CHAN_VOICE,
	{ "doors/aliendoor3.wav" } };
static const sound_script_default_t SOUND_DENY = { "AirTank.Deny", CHAN_BODY,
	{ "player/pl_swim2.wav" } };

BEGIN_DATADESC( CAirtank )
	DEFINE_FIELD( m_state, FIELD_INTEGER ),
	DEFINE_FUNCTION( TankThink ),
	DEFINE_FUNCTION( TankTouch ),
END_DATADESC()

void CAirtank :: Spawn( void )
{
	Precache( );

	// motor
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;

	SET_MODEL( edict(), "models/w_oxygen.mdl" );
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 36 ));
	UTIL_SetOrigin( this, GetLocalOrigin( ));

	SetTouch( &CAirtank::TankTouch );
	SetThink( &CAirtank::TankThink );

	pev->flags |= FL_MONSTER;
	pev->takedamage = DAMAGE_YES;
	pev->health = 20;
	pev->dmg = 50;
	m_state = 1;
}

void CAirtank::Precache( void )
{
	PrecacheSoundScript( SOUND_HOOK_AIRTANK_REFILL );
	PRECACHE_MODEL("models/w_oxygen.mdl");

	PrecacheSoundScript( SOUND_SUPPLY );
	PrecacheSoundScript( SOUND_DENY );
}


void CAirtank :: Killed( entvars_t *pevAttacker, int iGib )
{
	pev->owner = ENT( pevAttacker );

	// UNDONE: this should make a big bubble cloud, not an explosion

	Explode( GetAbsOrigin(), Vector( 0, 0, -1 ) );
}


void CAirtank::TankThink( void )
{
	EmitSoundScript( "AirTank.Refill" );

	// Fire trigger
	m_state = 1;
	SUB_UseTargets( this, USE_TOGGLE, 0 );
}


void CAirtank::TankTouch( CBaseEntity *pOther )
{
	if ( !pOther->IsPlayer() )
		return;

	if (!m_state)
	{
		// "no oxygen" sound
		EmitSoundScript( "AirTank.Deny" );
		return;
	}
		
	// give player 12 more seconds of air
	pOther->pev->air_finished = gpGlobals->time + 12;

	// suit recharge sound
	EmitSoundScript( "AirTank.Supply" );

	// recharge airtank in 30 seconds
	pev->nextthink = gpGlobals->time + 30;
	m_state = 0;
	SUB_UseTargets( this, USE_TOGGLE, 1 );
}

