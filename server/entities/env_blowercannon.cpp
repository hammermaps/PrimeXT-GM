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
// Fires projectiles from a place into a direction or at a target

#include "cbase.h"
#include "key_reader.h"
#include "locus.h"
#include "projectiles.h"

#define SF_BLOWERCANNON_NO_FIRST_DELAY	32

class CBlowerCannon : public CBaseDelay
{
	DECLARE_CLASS( CBlowerCannon, CBaseDelay );
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void Think( void );
	STATE GetState( void ) { return m_iState; }

	DECLARE_DATADESC();

private:
	enum { FIRE_ONCE = 2 };

	const char *ProjectileName( void ) const;
	void Shoot( void );

	int	m_iWeapType = -1;	// names of Opposing Force, projectile_name wins
	int	m_iFireType;
	float	m_flZOffset;
	float	m_flDetonationDelay;
	string_t	m_iszOwner;
	string_t	m_iszPosition;
	string_t	m_iszDirection;
	string_t	m_iszProjectile;
	BOOL	m_fUsable;
};

LINK_ENTITY_TO_CLASS( env_blowercannon, CBlowerCannon );

BEGIN_DATADESC( CBlowerCannon )
	DEFINE_FIELD( m_iWeapType, FIELD_INTEGER ),
	DEFINE_FIELD( m_iFireType, FIELD_INTEGER ),
	DEFINE_FIELD( m_flZOffset, FIELD_FLOAT ),
	DEFINE_FIELD( m_flDetonationDelay, FIELD_FLOAT ),
	DEFINE_FIELD( m_iszOwner, FIELD_STRING ),
	DEFINE_FIELD( m_iszPosition, FIELD_STRING ),
	DEFINE_FIELD( m_iszDirection, FIELD_STRING ),
	DEFINE_FIELD( m_iszProjectile, FIELD_STRING ),
	DEFINE_FIELD( m_fUsable, FIELD_BOOLEAN ),
END_DATADESC()

void CBlowerCannon::KeyValue( KeyValueData *pkvd )
{
	if ( ReadKey( pkvd, "weaptype", m_iWeapType ) || ReadKey( pkvd, "firetype", m_iFireType )
		|| ReadKey( pkvd, "zoffset", m_flZOffset ) || ReadKey( pkvd, "detonation_delay", m_flDetonationDelay )
		|| ReadStringKey( pkvd, "projectile_owner", m_iszOwner ) || ReadStringKey( pkvd, "position", m_iszPosition )
		|| ReadStringKey( pkvd, "direction", m_iszDirection ) || ReadStringKey( pkvd, "projectile_name", m_iszProjectile ))
		return;
	BaseClass::KeyValue( pkvd );
}

const char *CBlowerCannon::ProjectileName( void ) const
{
	if ( !FStringNull( m_iszProjectile ))
		return STRING( m_iszProjectile );

	static const char *const names[] = { "squidspit", "spore rocket", "spore bouncy", "shock_beam", "displacer_ball", "squidtoxicspit" };
	return m_iWeapType >= 0 && m_iWeapType < (int)ARRAYSIZE( names ) ? names[m_iWeapType] : "";
}

void CBlowerCannon::Precache( void )
{
	m_fUsable = PrecacheProjectile( this, ProjectileName( ));
}

void CBlowerCannon::Spawn( void )
{
	Precache();
	if ( m_flDelay <= 0.0f && m_iFireType != FIRE_ONCE )
		m_flDelay = 1.0f;
	m_iState = STATE_OFF;
}

void CBlowerCannon::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !m_fUsable || !ShouldToggle( useType, m_iState == STATE_ON ))
		return;

	if ( m_iState == STATE_ON )
	{
		m_iState = STATE_OFF;
		DontThink();
		return;
	}

	m_iState = STATE_ON;
	m_hActivator = pActivator;
	const float delay = FBitSet( pev->spawnflags, SF_BLOWERCANNON_NO_FIRST_DELAY ) ? 0.0f : m_flDelay;
	if ( delay > 0.0f )
		SetNextThink( delay );
	else
		Think();	// the place of the activator is right only now
}

void CBlowerCannon::Think( void )
{
	Shoot();
	if ( m_iFireType == FIRE_ONCE )
		m_iState = STATE_OFF;
	else
		SetNextThink( m_flDelay );
}

void CBlowerCannon::Shoot( void )
{
	projectile_launch_t launch;
	launch.name = ProjectileName();
	launch.angles = GetAbsAngles();

	if ( !TryCalcLocus_Place( this, m_hActivator, m_iszPosition, launch.origin ))
		return;

	if ( !FStringNull( m_iszDirection ) || !FStringNull( pev->target ))
	{
		if ( !FStringNull( m_iszDirection ))
		{
			if ( !TryCalcLocus_Velocity( this, m_hActivator, STRING( m_iszDirection ), launch.direction ))
				return;
		}
		else
		{
			CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, STRING( pev->target ), m_hActivator );
			if ( !target )
				return;
			launch.direction = target->GetAbsOrigin() - launch.origin;
		}
		launch.direction.z += m_flZOffset;
		launch.direction = launch.direction.Normalize();
		launch.angles = UTIL_VecToAngles( launch.direction );
	}
	else
	{
		UTIL_MakeVectorsPrivate( launch.angles, launch.direction, NULL, NULL );
	}

	CBaseEntity *owner = FStringNull( m_iszOwner ) ? NULL : UTIL_FindEntityByTargetname( NULL, STRING( m_iszOwner ), m_hActivator );
	launch.owner = owner ? owner : this;
	launch.speed = pev->speed;
	launch.time = m_flDetonationDelay;
	LaunchProjectile( launch );
}
