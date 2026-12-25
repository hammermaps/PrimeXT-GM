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
/*

===== bmodels.cpp ========================================================

  spawn, think, and use functions for entities that use brush models

*/
#include "func_pushable.h"
#include "entity_sounds.h"

extern cvar_t g_physics_pushables;

// like a wooden box with something in it, floats half out of the water
constexpr float k_PushableDensity = MetricDensityToEngine( 500.0f );

BEGIN_DATADESC( CPushable )
	DEFINE_FIELD( m_maxSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_soundTime, FIELD_TIME ),
	DEFINE_FIELD( m_fPhysics, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flDensity, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_fToggleable, FIELD_BOOLEAN, "toggleable_push" ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( func_pushable, CPushable );

static const sound_script_default_t SOUND_MOVE = { "Pushable.Move", CHAN_WEAPON,
	{ "debris/pushbox1.wav", "debris/pushbox2.wav", "debris/pushbox3.wav" }, PITCH_NORM, 0.5f };

void CPushable :: Spawn( void )
{
	if ( pev->spawnflags & SF_PUSH_BREAKABLE )
		BaseClass::Spawn();
	else
		Precache( );

	pev->movetype = MOVETYPE_PUSHSTEP;

	if( FBitSet( pev->spawnflags, SF_PUSH_BSPCOLLISION ))
		pev->solid = SOLID_BSP;
	else 
		pev->solid = SOLID_BBOX;

	SET_MODEL( edict(), STRING(pev->model) );

	if ( pev->friction > 399 )
		pev->friction = 399;

	m_maxSpeed = 400 - pev->friction;
	SetBits( pev->flags, FL_FLOAT );
	pev->friction = 0;

	Vector origin = GetLocalOrigin();
	origin.z += 1; // Pick up off of the floor
	UTIL_SetOrigin( this, origin );

	if( SpawnBody( ))
		return;

	// Multiply by area of the box's cross-section (assume 1000 units^3 standard volume)
	pev->skin = ( pev->skin * (pev->maxs.x - pev->mins.x) * (pev->maxs.y - pev->mins.y) ) * 0.0005;
	m_soundTime = 0;

	m_pUserData = WorldPhysic->CreateKinematicBodyFromEntity( this );
}


// the classic movement stays if this fails
bool CPushable :: SpawnBody( void )
{
	const bool wanted = m_fPhysics;

	m_soundTime = 0;
	m_flBodyPushTime = 0;
	m_fPhysics = FALSE;
	if(( !wanted && g_physics_pushables.value <= 0.0f ) || !WorldPhysic->Initialized( ) || m_hParent != NULL )
		return false;

	if( !UTIL_CanRotate( this ))
	{
		// it would turn around the origin of the map
		if( wanted )
			ALERT( at_error, "func_pushable %s at %.f %.f %.f needs an origin brush for physics\n", GetTargetname(), Center().x, Center().y, Center().z );
		return false;
	}

	if( m_flDensity <= 0.0f )
		m_flDensity = k_PushableDensity;

	m_pUserData = WorldPhysic->CreateBodyFromEntity( this );
	if( !m_pUserData )
		return false;

	m_fPhysics = TRUE;
	pev->movetype = MOVETYPE_PHYSIC;
	pev->solid = SOLID_CUSTOM;
	pev->skin = 0;	// the density decides if it floats
	ClearBits( pev->flags, FL_FLOAT );
	RelinkEntity( TRUE );
	return true;
}


void CPushable :: Precache( void )
{
	PrecacheSoundScript( SOUND_MOVE );

	if ( pev->spawnflags & SF_PUSH_BREAKABLE )
		BaseClass::Precache( );
}


void CPushable :: KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq(pkvd->szKeyName, "size") )
	{
		int bbox = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;

		switch( bbox )
		{
		case 0:	// Point
			UTIL_SetSize(pev, Vector(-8, -8, -8), Vector(8, 8, 8));
			break;

		case 2: // Big Hull!?!?	!!!BUGBUG Figure out what this hull really is
			UTIL_SetSize(pev, VEC_DUCK_HULL_MIN*2, VEC_DUCK_HULL_MAX*2);
			break;

		case 3: // Player duck
			UTIL_SetSize(pev, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX);
			break;

		default:
		case 1: // Player
			UTIL_SetSize(pev, VEC_HULL_MIN, VEC_HULL_MAX);
			break;
		}

	}
	else if ( FStrEq(pkvd->szKeyName, "physics") )
	{
		m_fPhysics = atoi(pkvd->szValue) != 0;
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq(pkvd->szKeyName, "density") )
	{
		m_flDensity = MetricDensityToEngine( atof(pkvd->szValue) );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "toggleable_push" ))
	{
		m_fToggleable = atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
	}
	else if ( FStrEq(pkvd->szKeyName, "buoyancy") )
	{
		pev->skin = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		BaseClass::KeyValue( pkvd );
}


// Pull the func_pushable
void CPushable :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	// the player uses it directly to pull it, everything else is a trigger
	if( m_fToggleable && ( !pCaller || !pCaller->IsPlayer( )))
	{
		if( ShouldToggle( useType, !FBitSet( pev->spawnflags, SF_PUSH_LOCKED )))
			pev->spawnflags ^= SF_PUSH_LOCKED;
		return;
	}

	if ( !pActivator || !pActivator->IsPlayer() )
	{
		if ( pev->spawnflags & SF_PUSH_BREAKABLE )
			this->CBreakable::Use( pActivator, pCaller, useType, value );
		return;
	}

	if ( pActivator->GetAbsVelocity() != g_vecZero )
		Move( pActivator, 0 );
}


int CPushable :: ObjectCaps( void )
{
	int flags = (BaseClass :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION);

	if (FBitSet (pev->spawnflags, SF_PUSH_HOLDABLE))
		flags |= FCAP_HOLDABLE_ITEM;
	else
		flags |= FCAP_CONTINUOUS_USE;

	if( IsBody( ))
		flags |= FCAP_HOLD_ANGLES;

	return flags;
}

void CPushable :: OnClearParent( void ) 
{
	ClearGroundEntity (); 
}

void CPushable :: Touch( CBaseEntity *pOther )
{
	if( pOther == g_pWorld )
		return;

	Move( pOther, 1 );
}


void CPushable :: Move( CBaseEntity *pOther, int push )
{
	entvars_t*	pevToucher = pOther->pev;
	int playerTouch = 0;

	// Now crossbow bolts, grenades roaches and other stuff with null size can't moving pushables anyway
	if( pOther->IsPointSized() || FBitSet( pev->spawnflags, SF_PUSH_LOCKED ))
		return;

	if( IsBody( ))
	{
		MoveBody( pOther, push != 0 );
		return;
	}

	// Is entity standing on this pushable ?
	if( FBitSet( pevToucher->flags, FL_ONGROUND ) && pOther->GetGroundEntity() == this )
	{
		// Only push if floating
		if( pev->waterlevel > 0 )
		{
			Vector vecVelocity = GetAbsVelocity();
			vecVelocity.z += pOther->GetAbsVelocity().z * 0.1;
			SetAbsVelocity( vecVelocity );
		}
		return;
	}

	// g-cont. fix pushable acceleration bug
	if ( pOther->IsPlayer() )
	{
		// Don't push unless the player is pushing forward and NOT use (pull)
		if ( push && !(pevToucher->button & (IN_FORWARD|IN_MOVERIGHT|IN_MOVELEFT|IN_BACK)) )
			return;
		if ( !push && !(pevToucher->button & (IN_BACK)) ) return;
			playerTouch = 1;
	}

	TraceResult tr = UTIL_GetGlobalTrace();

	float factor = DotProduct( pevToucher->velocity.Normalize(), tr.vecPlaneNormal );

	if( push && factor >= -0.3f )
		return;	// just tocuhing not pushed

	if ( playerTouch )
	{
		if ( !(pevToucher->flags & FL_ONGROUND) )	// Don't push away from jumping/falling players unless in water
		{
			if ( pev->waterlevel < 1 )
				return;
			else 
				factor = 0.1;
		}
		else
			factor = 1;
	}
	else 
		factor = 0.25;

	Vector vecAbsVelocity = GetAbsVelocity();

	vecAbsVelocity.x += pevToucher->velocity.x * factor;
	vecAbsVelocity.y += pevToucher->velocity.y * factor;

	float length = sqrt( vecAbsVelocity.x * vecAbsVelocity.x + vecAbsVelocity.y * vecAbsVelocity.y );
	if ( push && (length > MaxSpeed()) )
	{
		vecAbsVelocity.x = (vecAbsVelocity.x * MaxSpeed() / length );
		vecAbsVelocity.y = (vecAbsVelocity.y * MaxSpeed() / length );
	}

	SetAbsVelocity( vecAbsVelocity );

	if ( playerTouch )
	{
		Vector vecToucherVelocity = pOther->GetAbsVelocity();
		vecToucherVelocity.x = vecAbsVelocity.x;
		vecToucherVelocity.y = vecAbsVelocity.y;
		pOther->SetAbsVelocity( vecToucherVelocity );

		PushSound( length > 0 && FBitSet( pev->flags, FL_ONGROUND ));
	}
}

void CPushable :: PushSound( bool moving )
{
	if(( gpGlobals->time - m_soundTime ) <= 0.7f )
		return;

	m_soundTime = gpGlobals->time;
	if( moving )
		EmitSoundScript( "Pushable.Move" );
	else StopSoundScript( "Pushable.Move" );
}

// The body gets the speed of whoever moves it. Weight only matters between
// bodies, the friction of the entity limits the speed as in the classic movement.
void CPushable :: MoveBody( CBaseEntity *pOther, bool push )
{
	// other bodies push by themselves
	if( m_flBodyPushTime == gpGlobals->time || ( !pOther->IsPlayer() && !pOther->IsMonster( )))
		return;

	if( FBitSet( pOther->pev->flags, FL_ONGROUND ) && pOther->GetGroundEntity() == this )
		return;

	Vector dir = pOther->GetAbsVelocity();
	float speed = dir.Length2D() * 0.25f;

	if( pOther->IsPlayer( ))
	{
		const int buttons = pOther->pev->button;
		if( !FBitSet( pOther->pev->flags, FL_ONGROUND ) && pOther->pev->waterlevel < 1 )
			return;
		if( !push && !FBitSet( buttons, IN_BACK ))
			return;

		// the box has stopped the player, so the velocity says little
		Vector forward, right;
		UTIL_MakeVectorsPrivate( Vector( 0.0f, pOther->pev->v_angle.y, 0.0f ), forward, right, NULL );
		dir = g_vecZero;
		if( FBitSet( buttons, IN_FORWARD )) dir += forward;
		if( FBitSet( buttons, IN_BACK )) dir -= forward;
		if( FBitSet( buttons, IN_MOVERIGHT )) dir += right;
		if( FBitSet( buttons, IN_MOVELEFT )) dir -= right;
		speed = CVAR_GET_FLOAT( "sv_maxspeed" ) * ( FBitSet( pOther->pev->flags, FL_DUCKING ) ? 0.33f : 0.6f );
	}

	dir.z = 0.0f;
	if( dir.Length() < 0.1f )
		return;
	dir = dir.Normalize();

	Vector toBody = Center() - pOther->Center();
	toBody.z = 0.0f;
	if( push && DotProduct( dir, toBody.Normalize( )) < 0.3f )
		return; // it was only touched

	speed = Q_min( speed, MaxSpeed( ));
	const Vector velocity = GetAbsVelocity();
	const float missing = speed - DotProduct( velocity, dir );
	if( missing > 0.0f )
	{
		// commands of players come between the steps, nothing may add up
		WorldPhysic->SetVelocity( this, velocity + dir * Q_min( missing, 60.0f ));

		// it should slide and not roll, gravity still tilts it at edges
		const Vector spin = GetAbsAvelocity();
		WorldPhysic->SetAvelocity( this, Vector( spin.x * 0.2f, spin.y * 0.2f, spin.z ));
	}
	m_flBodyPushTime = gpGlobals->time;

	if( pOther->IsPlayer( ))
		PushSound( speed > 0.0f );
}

void CPushable :: TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	if( IsBody( ))
	{
		float factor = 0.0f;
		if( FBitSet( bitsDamageType, DMG_CLUB ))
			factor = 4000.0f;
		else if( FBitSet( bitsDamageType, DMG_BULLET ))
			factor = 1000.0f;
		else if( FBitSet( bitsDamageType, DMG_BLAST ))
			factor = 30000.0f;
		if( factor > 0.0f )
			WorldPhysic->AddImpulse( this, vecDir, ptr->vecEndPos - vecDir, factor );
	}
	BaseClass::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

void CPushable :: SetObjectCollisionBox( void )
{
	if( IsBody( ))
		WorldPhysic->UpdateEntityAABB( this );
	else BaseClass::SetObjectCollisionBox();
}

int CPushable::TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType )
{
	if ( pev->spawnflags & SF_PUSH_BREAKABLE )
		return CBreakable::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );

	return 1;
}

BOOL CPushable::IsPushable( void ) 
{
	return TRUE; 
}