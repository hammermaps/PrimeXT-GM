/*
env_extinguisher.cpp - blast of a fire extinguisher
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "entity_sounds.h"
#include "env_sprite.h"

#define SF_EXTINGUISHER_REPEATABLE	1

static const sound_script_default_t SOUND_START = { "Extinguisher.Start", CHAN_WEAPON, { "weapons/explode3.wav" }, PITCH_NORM, 1.0f, ATTN_STATIC };
static const sound_script_default_t SOUND_SIZZLE = { "Extinguisher.Sizzle", CHAN_VOICE, { "ambience/steamjet1.wav" }, PITCH_NORM, 1.0f, ATTN_STATIC };

constexpr float BLAST_TIME = 1.5f;
constexpr const char *BLAST_SPRITE = "sprites/xsmoke1.spr";

class CEnvExtinguisher : public CPointEntity
{
	DECLARE_CLASS( CEnvExtinguisher, CPointEntity );
public:
	void Precache( void );
	void Spawn( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void Think( void );
	STATE GetState( void ) { return m_bActive ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	bool	m_bActive;
};

LINK_ENTITY_TO_CLASS( env_extinguisher, CEnvExtinguisher );

BEGIN_DATADESC( CEnvExtinguisher )
	DEFINE_FIELD( m_bActive, FIELD_BOOLEAN ),
END_DATADESC()

void CEnvExtinguisher::Precache( void )
{
	PrecacheSoundScript( SOUND_START );
	PrecacheSoundScript( SOUND_SIZZLE );
	PRECACHE_MODEL( BLAST_SPRITE );
}

void CEnvExtinguisher::Spawn( void )
{
	Precache();
}

void CEnvExtinguisher::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( m_bActive )
		return;

	m_bActive = true;
	EmitSoundScript( SOUND_START.name );
	EmitSoundScript( SOUND_SIZZLE.name );

	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector forward = gpGlobals->v_forward;
	const float scales[] = { 1.0f, 1.5f, 1.75f };
	for( int i = 0; i < ARRAYSIZE( scales ); i++ )
	{
		CSprite *pSprite = CSprite::SpriteCreate( BLAST_SPRITE, GetAbsOrigin() + forward * ( i * 16.0f ), TRUE );
		if( !pSprite )
			continue;
		pSprite->SetTransparency( kRenderTransAdd, 255, 255, 255, 125, kRenderFxNone );
		pSprite->SetScale( scales[i] );
		pSprite->AnimateAndDie( Q_max( pSprite->Frames(), 1.0f ) / BLAST_TIME );
	}

	UTIL_FireTargets( GetTarget(), this, this, USE_ON );
	SetNextThink( BLAST_TIME );
}

void CEnvExtinguisher::Think( void )
{
	m_bActive = false;
	StopSoundScript( SOUND_SIZZLE.name );
	UTIL_FireTargets( GetTarget(), this, this, USE_OFF );
	if( !FBitSet( pev->spawnflags, SF_EXTINGUISHER_REPEATABLE ))
		UTIL_Remove( this );
}
