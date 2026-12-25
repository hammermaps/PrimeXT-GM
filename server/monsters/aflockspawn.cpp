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
//=========================================================
#include	"aflockspawn.h"
#include	"aflock.h"
#include "entity_sounds.h"
#include "key_reader.h"

LINK_ENTITY_TO_CLASS( monster_flyer_flock, CFlockingFlyerFlock );

static const sound_script_default_t SOUND_IDLE = { "FlockingFlyer.Idle", CHAN_WEAPON,
	{ "boid/boid_idle1.wav", "boid/boid_idle2.wav" } };
static const sound_script_default_t SOUND_ALERT = { "FlockingFlyer.Alert", CHAN_WEAPON,
	{ "boid/boid_alert1.wav", "boid/boid_alert2.wav" } };

BEGIN_DATADESC( CFlockingFlyerFlock )
	DEFINE_FIELD( m_cFlockSize, FIELD_INTEGER ),
	DEFINE_FIELD( m_flFlockRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_values.flySpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_values.turnRate, FIELD_FLOAT ),
	DEFINE_FIELD( m_values.checkDist, FIELD_FLOAT ),
	DEFINE_FIELD( m_values.tooCloseDist, FIELD_FLOAT ),
	DEFINE_FIELD( m_values.tooFarDist, FIELD_FLOAT ),
END_DATADESC()

//=========================================================
//=========================================================
void CFlockingFlyerFlock :: KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "iFlockSize"))
	{
		m_cFlockSize = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "flFlockRadius"))
	{
		m_flFlockRadius = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (!ReadKey( pkvd, "flySpeed", m_values.flySpeed ) && !ReadKey( pkvd, "turnRate", m_values.turnRate )
		&& !ReadKey( pkvd, "checkDist", m_values.checkDist ) && !ReadKey( pkvd, "tooCloseDist", m_values.tooCloseDist )
		&& !ReadKey( pkvd, "tooFarDist", m_values.tooFarDist ))
	{
		BaseClass::KeyValue( pkvd );
	}
}

//=========================================================
//=========================================================
void CFlockingFlyerFlock :: Spawn( )
{
	Precache( );
	SpawnFlock();

	REMOVE_ENTITY(ENT(pev));		// dump the spawn ent
}

//=========================================================
//=========================================================
void CFlockingFlyerFlock :: Precache( )
{
	//PRECACHE_MODEL("models/aflock.mdl");		
	PRECACHE_MODEL( !FStringNull( pev->model ) ? STRING( pev->model ) : "models/boid.mdl" );		

	PrecacheFlockSounds();
}


void CFlockingFlyerFlock :: PrecacheFlockSounds( void )
{
	PrecacheSoundScript( SOUND_IDLE );
	PrecacheSoundScript( SOUND_ALERT );
}

//=========================================================
//=========================================================
void CFlockingFlyerFlock :: SpawnFlock( void )
{
	float R = m_flFlockRadius;
	int iCount;
	Vector vecSpot;
	CFlockingFlyer *pBoid, *pLeader;

	pLeader = pBoid = NULL;

	for ( iCount = 0 ; iCount < m_cFlockSize ; iCount++ )
	{
		pBoid = GetClassPtr( (CFlockingFlyer *)NULL );

		if ( !pLeader ) 
		{
			// make this guy the leader.
			pLeader = pBoid;
			
			pLeader->m_pSquadLeader = pLeader;
			pLeader->m_pSquadNext = NULL;
		}

		vecSpot.x = RANDOM_FLOAT( -R, R );
		vecSpot.y = RANDOM_FLOAT( -R, R );
		vecSpot.z = RANDOM_FLOAT( 0, 16 );
		vecSpot = GetAbsOrigin() + vecSpot;

		UTIL_SetOrigin(pBoid, vecSpot);
		pBoid->pev->movetype = MOVETYPE_FLY;
		pBoid->pev->model = pev->model;
		pBoid->pev->scale = pev->scale;
		pBoid->m_values = m_values;
		pBoid->SpawnCommonCode();
		pBoid->pev->flags &= ~FL_ONGROUND;
		pBoid->SetAbsVelocity( g_vecZero );
		pBoid->SetAbsAngles( GetAbsAngles());
		
		pBoid->pev->frame = 0;
		pBoid->pev->nextthink = gpGlobals->time + 0.2;
		pBoid->SetThink( &CFlockingFlyer :: IdleThink );

		if ( pBoid != pLeader ) 
		{
			pLeader->SquadAdd( pBoid );
		}
	}
}