/*
particle_shooter.cpp - stream of sprites that move, grow and fade
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"
#include "user_messages.h"
#include "fx_flags.h"

class CParticleShooter : public CPointEntity
{
	DECLARE_CLASS( CParticleShooter, CPointEntity );
public:
	void Precache( void );
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void Think( void );
	STATE GetState( void ) { return IsActive() ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	bool IsActive( void ) const { return FBitSet( pev->spawnflags, PARTICLE_FL_ACTIVE ) != 0; }
	bool Shoot( void );

	int		m_iCount, m_iLeft;	// a count below 1 has no end
	float	m_flDelay;		// below 0: all at once
	float	m_flLife, m_flVariance;
	float	m_flFadeSpeed, m_flScaleSpeed;
	string_t	m_iszPosition, m_iszDirection;
	EHANDLE	m_hActivator;
	int		m_iSprite;		// not saved
};

LINK_ENTITY_TO_CLASS( particle_shooter, CParticleShooter );

BEGIN_DATADESC( CParticleShooter )
	DEFINE_KEYFIELD( m_iCount, FIELD_INTEGER, "num_particles" ),
	DEFINE_FIELD( m_iLeft, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_flDelay, FIELD_FLOAT, "fire_delay" ),
	DEFINE_KEYFIELD( m_flLife, FIELD_FLOAT, "particle_life" ),
	DEFINE_KEYFIELD( m_flVariance, FIELD_FLOAT, "vel_variance" ),
	DEFINE_KEYFIELD( m_flFadeSpeed, FIELD_FLOAT, "fade_speed" ),
	DEFINE_KEYFIELD( m_flScaleSpeed, FIELD_FLOAT, "scale_speed" ),
	DEFINE_KEYFIELD( m_iszPosition, FIELD_STRING, "position" ),
	DEFINE_KEYFIELD( m_iszDirection, FIELD_STRING, "direction" ),
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),
END_DATADESC()

void CParticleShooter::KeyValue( KeyValueData *pkvd )
{
	const struct { const char *name; float &value; } keys[] =
	{
		{ "fire_delay", m_flDelay }, { "particle_life", m_flLife }, { "vel_variance", m_flVariance }, { "fade_speed", m_flFadeSpeed },
		{ "scale_speed", m_flScaleSpeed }, { "particle_speed", pev->speed }, { "particle_size", pev->scale },
		{ "colour_red", pev->rendercolor.x }, { "colour_green", pev->rendercolor.y }, { "colour_blue", pev->rendercolor.z },
		{ "brightness", pev->renderamt },
	};

	pkvd->fHandled = TRUE;
	for( const auto &key : keys )
	{
		if( FStrEq( pkvd->szKeyName, key.name ))
		{
			key.value = Q_atof( pkvd->szValue );
			return;
		}
	}

	if( FStrEq( pkvd->szKeyName, "num_particles" ))
		m_iCount = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "position" ))
		m_iszPosition = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "direction" ))
		m_iszDirection = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CParticleShooter::Precache( void )
{
	if( FStringNull( pev->model ))
		pev->model = MAKE_STRING( "sprites/xsmoke1.spr" );
	m_iSprite = PRECACHE_MODEL( STRING( pev->model ));
}

void CParticleShooter::Spawn( void )
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;

	if( m_flDelay == 0.0f )
		m_flDelay = 0.1f;
	if( m_flLife <= 0.0f )
		m_flLife = 4.0f;
	if( pev->scale <= 0.0f )
		pev->scale = 16.0f;
	m_iLeft = m_iCount;

	if( IsActive( ))
		SetNextThink( 0.2f );
}

void CParticleShooter::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !ShouldToggle( useType, IsActive( )))
		return;

	m_hActivator = pActivator;
	if( IsActive( ))
	{
		ClearBits( pev->spawnflags, PARTICLE_FL_ACTIVE );
		DontThink();
	}
	else
	{
		SetBits( pev->spawnflags, PARTICLE_FL_ACTIVE );
		SetNextThink( 0.0f );
	}
}

void CParticleShooter::Think( void )
{
	const int count = m_flDelay < 0.0f ? bound( 1, m_iLeft, 256 ) : 1;
	for( int i = 0; i < count; i++ )
	{
		if( !Shoot( ))
			break;	// the entity that it needs is missing now, but may come later
	}

	// without an end, "all at once" is a permanent stream
	SetNextThink( Q_max( m_flDelay, m_flDelay < 0.0f ? 0.1f : 0.01f ));
	if( m_iCount <= 0 )
		return;

	m_iLeft -= count;
	if( m_iLeft > 0 )
		return;

	ClearBits( pev->spawnflags, PARTICLE_FL_ACTIVE );
	DontThink();
	if( FBitSet( pev->spawnflags, PARTICLE_FL_REPEATABLE ))
		m_iLeft = m_iCount;
	else UTIL_Remove( this );
}

bool CParticleShooter::Shoot( void )
{
	Vector origin, dir;
	if( !TryCalcLocus_Place( this, m_hActivator, m_iszPosition, origin ))
		return false;

	if( !FStringNull( m_iszDirection ))
	{
		if( !TryCalcLocus_Velocity( this, m_hActivator, STRING( m_iszDirection ), dir ))
			return false;
	}
	else if( !FStringNull( pev->target ))
	{
		Vector target;
		if( !TryCalcLocus_Position( this, m_hActivator, STRING( pev->target ), target ))
			return false;
		dir = target - origin;
	}
	else
	{
		UTIL_MakeVectors( GetAbsAngles( ));
		dir = gpGlobals->v_forward;
	}

	// variance in degrees, the same in all directions
	Vector angles = UTIL_VecToAngles( dir.Normalize( ));
	angles.x += RANDOM_FLOAT( -m_flVariance, m_flVariance );
	angles.y += RANDOM_FLOAT( -m_flVariance, m_flVariance );
	UTIL_MakeVectors( angles );
	const Vector velocity = gpGlobals->v_forward * pev->speed;

	MESSAGE_BEGIN( MSG_PVS, gmsgSpriteShot, origin );
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z );
		WRITE_COORD( velocity.x );
		WRITE_COORD( velocity.y );
		WRITE_COORD( velocity.z );
		WRITE_SHORT( m_iSprite );
		WRITE_BYTE( pev->spawnflags & 0xFF );
		WRITE_BYTE( pev->rendermode );
		WRITE_BYTE( pev->rendercolor.x );
		WRITE_BYTE( pev->rendercolor.y );
		WRITE_BYTE( pev->rendercolor.z );
		WRITE_BYTE( bound( 0, (int)pev->renderamt, 255 ));
		WRITE_SHORT( bound( 1, (int)( m_flLife * 10.0f ), 32767 ));
		WRITE_SHORT( pev->scale * 10.0f );
		WRITE_SHORT( pev->gravity * 100.0f );
		WRITE_SHORT( m_flFadeSpeed * 10.0f );
		WRITE_SHORT( m_flScaleSpeed * 10.0f );
		WRITE_BYTE( bound( 0, (int)pev->framerate, 255 ));
	MESSAGE_END();
	return true;
}
