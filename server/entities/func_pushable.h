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

#pragma once

#include "func_break.h"

// func_pushable (it's also func_breakable, so don't collide with those flags)
#define SF_PUSH_BREAKABLE		128
#define SF_PUSH_HOLDABLE		512	// item can be picked up by player
#define SF_PUSH_BSPCOLLISION		1024	// use BSP tree instead of bbox
#define SF_PUSH_LOCKED		(1<<24)	// can not be moved at the moment

class CPushable : public CBreakable
{
	DECLARE_CLASS( CPushable, CBreakable );
public:
	void	Spawn ( void );
	void	Precache( void );
	void	Touch ( CBaseEntity *pOther );
	void	Move( CBaseEntity *pMover, int push );
	void	KeyValue( KeyValueData *pkvd );
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void	OnClearParent( void );
	void	TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );
	void	SetObjectCollisionBox( void );
	virtual float GetDensity( void ) const { return m_flDensity; }

	virtual int ObjectCaps( void );
	STATE GetState( void ) { return FBitSet( pev->spawnflags, SF_PUSH_LOCKED ) ? STATE_OFF : STATE_ON; }

	inline float MaxSpeed( void ) { return m_maxSpeed; }
	
	// breakables use an overridden takedamage
	virtual int TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType );
	virtual BOOL IsPushable( void );
	
	DECLARE_DATADESC();

	float	m_maxSpeed;
	float	m_soundTime;
	BOOL	m_fPhysics;	// simulated by PhysX: tilts, stacks and falls from edges
	float	m_flDensity;
	BOOL	m_fToggleable;	// a trigger locks and unlocks it

private:
	bool	SpawnBody( void );
	void	MoveBody( CBaseEntity *pOther, bool push );
	void	PushSound( bool moving );
	bool	IsBody( void ) const { return m_fPhysics && m_iActorType == ACTOR_DYNAMIC; }

	float	m_flBodyPushTime;	// not saved, one push for each frame
};