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
// CONTROLLER HEADBALL
//=========================================================

#include	"controller_head_ball.h"
#include "entity_sounds.h"
#include "visuals.h"

LINK_ENTITY_TO_CLASS( controller_head_ball, CControllerHeadBall );

static const sound_script_default_t SOUND_HEAD_ELECTRO = { "Controller.HeadElectro", CHAN_STATIC,
	{ "weapons/electro4.wav" }, { 140, 160 }, 0.5f };

static const visual_default_t VISUAL_BALL = visual_default_t( "Controller.HeadBall" ).Model( "sprites/xspark4.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 255 ).Scale( 2.0f );
// to the victim and to the walls it crawls along
static const visual_default_t VISUAL_BEAM = visual_default_t( "Controller.HeadBallBeam" ).Model( "sprites/laserbeam.spr" )
	.Color( 255, 255, 255 ).Alpha( 255 ).Beam( 20, 0, 10 ).Framerate( 10.0f ).Life( 0.3f );
// its radius follows the brightness of the ball
static const visual_default_t VISUAL_LIGHT = visual_default_t( "Controller.HeadBallLight" ).Color( 255, 255, 255 ).Life( 0.2f );

BEGIN_DATADESC( CControllerHeadBall )
	DEFINE_FUNCTION( HuntThink ),
	DEFINE_FUNCTION( DieThink ),
	DEFINE_FUNCTION( BounceTouch ),
END_DATADESC()

void CControllerHeadBall :: Spawn( void )
{
	Precache( );
	// motor
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;

	ApplyVisual( this, GetVisual( VISUAL_BALL ));

	UTIL_SetSize( pev, g_vecZero, g_vecZero );

	SetThink( &CControllerHeadBall::HuntThink );
	SetTouch( &CControllerHeadBall::BounceTouch );

	m_vecIdeal = Vector( 0, 0, 0 );

	pev->nextthink = gpGlobals->time + 0.1;

	m_hOwner = Instance( pev->owner );
	pev->dmgtime = gpGlobals->time;
}


void CControllerHeadBall :: Precache( void )
{
	for( const visual_default_t *visual : { &VISUAL_BALL, &VISUAL_BEAM, &VISUAL_LIGHT } )
		PrecacheVisual( *visual );
	PRECACHE_MODEL("sprites/xspark1.spr");

	PrecacheSoundScript( SOUND_HEAD_ELECTRO );
}


void CControllerHeadBall :: HuntThink( void  )
{
	SetNextThink( 0.1 );
	pev->renderamt -= 5;
	Vector vecOrigin = GetAbsOrigin();

	SendVisualElight( entindex(), vecOrigin, pev->renderamt / 16, GetVisual( VISUAL_LIGHT ));

	// check world boundaries
	if( gpGlobals->time - pev->dmgtime > 5 || pev->renderamt < 64 || m_hEnemy == NULL || m_hOwner == NULL || !IsInWorld( FALSE ))
	{
		SetTouch( NULL );
		UTIL_Remove( this );
		return;
	}

	MovetoTarget( m_hEnemy->Center( ) );

	if ((m_hEnemy->Center() - GetAbsOrigin()).Length() < 64)
	{
		TraceResult tr;

		UTIL_TraceLine( GetAbsOrigin(), m_hEnemy->Center(), dont_ignore_monsters, ENT(pev), &tr );

		CBaseEntity *pEntity = CBaseEntity::Instance(tr.pHit);
		if (pEntity != NULL && pEntity->pev->takedamage)
		{
			ClearMultiDamage( );
			pEntity->TraceAttack( m_hOwner->pev, gSkillData.controllerDmgZap, GetAbsVelocity(), &tr, DMG_SHOCK );
			ApplyMultiDamage( pev, m_hOwner->pev );
		}

		SendVisualBeamToPoint( this, tr.vecEndPos, GetVisual( VISUAL_BEAM ));

		EmitAmbientSoundScript( tr.vecEndPos, "Controller.HeadElectro" );

		m_flNextAttack = gpGlobals->time + 3.0;

		SetThink( &CControllerHeadBall::DieThink );
		pev->nextthink = gpGlobals->time + 0.3;
	}

	// Crawl( );
}


void CControllerHeadBall :: DieThink( void  )
{
	UTIL_Remove( this );
}


void CControllerHeadBall :: MovetoTarget( Vector vecTarget )
{
	// accelerate
	float flSpeed = m_vecIdeal.Length();
	if (flSpeed == 0)
	{
		m_vecIdeal = GetAbsVelocity();
		flSpeed = m_vecIdeal.Length();
	}

	if (flSpeed > 400)
	{
		m_vecIdeal = m_vecIdeal.Normalize( ) * 400;
	}
	m_vecIdeal = m_vecIdeal + (vecTarget - GetAbsOrigin()).Normalize() * 100;
	SetAbsVelocity( m_vecIdeal );
}



void CControllerHeadBall :: Crawl( void  )
{

	Vector vecAim = Vector( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ) ).Normalize( );
	Vector vecPnt = GetAbsOrigin() + GetAbsVelocity() * 0.3 + vecAim * 64;

	SendVisualBeamToPoint( this, vecPnt, GetVisual( VISUAL_BEAM ));
}


void CControllerHeadBall::BounceTouch( CBaseEntity *pOther )
{
	Vector vecDir = m_vecIdeal.Normalize( );

	TraceResult tr = UTIL_GetGlobalTrace( );

	float n = -DotProduct(tr.vecPlaneNormal, vecDir);

	vecDir = 2.0 * tr.vecPlaneNormal * n + vecDir;

	m_vecIdeal = vecDir * m_vecIdeal.Length();
}